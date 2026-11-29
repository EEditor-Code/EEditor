#include "ClangFunction.h"
#include "CppInfo.h"
#include <DefineLibReflection.h>
#include <ECommonDefines.h>

#include <clang-c/Index.h>

#include <iostream>
#include <map>
#include <string>
#include <vector>

// #define SPDLOG_ACTIVE_LEVEL SPDLOG_LEVEL_DEBUG

// 类内成员序号计数器:callBackClass 按头文件声明顺序访问子节点,
// 统一递增后赋给 Function/Variable 的 index,用于恢复成员原始排列顺序。
// 当前解析流程为单线程串行 visitChildren,每个类由 cursorToClassPtr 清零。
static int s_memberIndex = 0;

static CppInfo::AccessLevel toAccessLevel(CX_CXXAccessSpecifier access)
{
    switch (access) {
        case CX_CXXPublic:    return CppInfo::AccessPublic;
        case CX_CXXProtected: return CppInfo::AccessProtected;
        default:              return CppInfo::AccessPrivate;
    }
}

/**折叠行内连续空格(保留单空格)—— 去注释标记后的对齐/缩进残留清理*/
static EString collapseSpaces(const EString& s)
{
    EString out;
    out.reserve(s.size());
    bool prevSpace = false;
    for (char c : s)
    {
        if (c == ' ')
        {
            if (prevSpace) continue;
            prevSpace = true;
        }
        else
        {
            prevSpace = false;
        }
        out += c;
    }
    return out;
}

/**注释文本 → 多行描述: 逐行折叠空格 + trim; 空行丢弃; 以 \n 连接。
 * 多行注释保留分段(属性说明 tooltip 按行显示), 不再压成一行。*/
static EString commentTextToLines(const EString& text)
{
    EString joined;
    for (const EString& lineRaw : EStringUtil::split(text, "\n"))
    {
        const EString line = collapseSpaces(lineRaw);
        const size_t b = line.find_first_not_of(' ');
        if (b == EString::npos) continue;
        const size_t e = line.find_last_not_of(' ');
        if (!joined.empty()) joined += '\n';
        joined += line.substr(b, e - b + 1);
    }
    return joined;
}

// 注释解析结果(2026-10-09 双语规范): 中文说明 + 英文说明 + 只读标记 + 中文显示名
struct CommentParseResult
{
    EString descZh;
    EString descEN;
    EString nameCN;///< \nameCN(可选): 属性/函数的中文显示名(不写则该类显示走 i18n 表/代码名回退)
    bool ifReadOnly = false;
};

// 原始文档注释 → 双语说明(属性与函数共用)。
// 规范格式(见 PluginUIQt/readme §十八):
//   /*!
//       \brief 中文说明
//       \~english English description
//       \nameCN 中文显示名
//       \editable false
//   */
// 兼容: 无 \~english 的旧注释 → 全部作为中文说明(行尾 @editable 亦识别)。
// 顺序要点: 四个尾随注释标记(///< 、//!< 、/**< 、/*!<)必须先于通用标记剥离 ——
// 否则块尾随注释会在描述头部残留一个 "<"; 同理 "/*!" 必须先于 "/*"。
static CommentParseResult parseComment(const EString& rawComment)
{
    CommentParseResult result;
    EString text = rawComment;
    result.ifReadOnly = (text.find("@editable false") != EString::npos)
                     || (text.find("\\editable false") != EString::npos);

    text = EStringUtil::replace(text, "@editable false", "");
    text = EStringUtil::replace(text, "@editable true", "");
    text = EStringUtil::replace(text, "\\editable false", "");
    text = EStringUtil::replace(text, "\\editable true", "");
    text = EStringUtil::replace(text, "\r", "");
    text = EStringUtil::replace(text, "///<", "");
    text = EStringUtil::replace(text, "//!<", "");
    text = EStringUtil::replace(text, "/**<", "");
    text = EStringUtil::replace(text, "/*!<", "");
    text = EStringUtil::replace(text, "///", "");
    text = EStringUtil::replace(text, "//!", "");
    text = EStringUtil::replace(text, "/*!", "");
    text = EStringUtil::replace(text, "//", "");
    text = EStringUtil::replace(text, "/*", "");
    text = EStringUtil::replace(text, "*/", "");
    text = EStringUtil::replace(text, "*", "");

    // \nameCN <中文显示名>: 整行命令(取首个); 该行从描述文本中剔除, 不混入说明
    {
        EString kept;
        bool first = true;
        for (const EString& lineRaw : EStringUtil::split(text, "\n"))
        {
            const EString line = collapseSpaces(lineRaw);
            const size_t b = line.find_first_not_of(' ');
            if (b != EString::npos && EStringUtil::left(line.substr(b), 7) == "\\nameCN")
            {
                if (result.nameCN.empty())
                {
                    const size_t t = line.find_first_not_of(' ', b + 7);
                    if (t != EString::npos)
                    {
                        result.nameCN = line.substr(t);
                    }
                }
                continue;
            }
            if (!first)
            {
                kept += '\n';
            }
            kept += line;
            first = false;
        }
        text = kept;
    }

    // 双语分段: \~english 起为英文段; \~chinese 可显式标注中文段起(Doxygen 语言分段约定)
    const EString kEn = "\\~english";
    const EString kZh = "\\~chinese";
    const size_t posEn = text.find(kEn);
    const size_t posZh = text.find(kZh);

    EString zhPart;
    EString enPart;
    if (posEn != EString::npos && posZh != EString::npos && posZh < posEn)
    {
        zhPart = text.substr(posZh + kZh.size(), posEn - (posZh + kZh.size()));
        enPart = text.substr(posEn + kEn.size());
    }
    else if (posEn != EString::npos)
    {
        zhPart = text.substr(0, posEn);
        enPart = text.substr(posEn + kEn.size());
    }
    else if (posZh != EString::npos)
    {
        zhPart = text.substr(posZh + kZh.size());
    }
    else
    {
        zhPart = text;
    }

    zhPart = EStringUtil::replace(zhPart, "\\brief", "");
    enPart = EStringUtil::replace(enPart, "\\brief", "");
    result.descZh = commentTextToLines(zhPart);
    result.descEN = commentTextToLines(enPart);
    return result;
}




EString ClangFunction::CXStringToEString(const CXString& s)
{
    // ELOG_DEBUG("cxstring=%s",clang_getCString(s));
    const char* cstr = clang_getCString(s);
    EString str(cstr ? cstr : "");
    // ELOG_DEBUG("EString=%s",str.data());

    clang_disposeString(s);

    return str;
}

EString ClangFunction::getCursorFullName(CXCursor cursor)
{
	EString name;
	while (clang_isDeclaration(clang_getCursorKind(cursor)) != 0)
	{
		EString cur = CXStringToEString(clang_getCursorSpelling(cursor));
		if (name.empty())
		{
			name = cur;
		}
		else
		{
			name = cur + "::" + name;
		}
		cursor = clang_getCursorSemanticParent(cursor);
	}

	return name;
}

EString ClangFunction::getCXTypeName(const CXType& type)
{
	//TODO: unfortunately, this isn't good enough. It only works as long as the
	// type is fully qualified.
	return CXStringToEString(clang_getTypeSpelling(type));
}

EString ClangFunction::getCursorFile(const CXCursor& cursor)
{
	CXSourceLocation location = clang_getCursorLocation(cursor);
	CXFile file;
	clang_getSpellingLocation(location, &file, nullptr, nullptr, nullptr);
	return CXStringToEString(clang_getFileName(file));
}


bool ClangFunction::IsRecursivelyPublic(CXCursor cursor)
{
	while (clang_isDeclaration(clang_getCursorKind(cursor)) != 0)
	{
		auto access = clang_getCXXAccessSpecifier(cursor);
		if (access == CX_CXXPrivate || access == CX_CXXProtected)
		{
			return false;
		}

		if (clang_getCursorLinkage(cursor) == CXLinkage_Internal)
		{
			return false;
		}

		if (clang_getCursorKind(cursor) == CXCursor_Namespace
				&& CXStringToEString(clang_getCursorSpelling(cursor)).empty())
		{
			// Anonymous namespace.
			return false;
		}

		cursor = clang_getCursorSemanticParent(cursor);
	}

	return true;
}

void ClangFunction::fileToCollection(CppInfo::CppFilePtr filePtr, CppInfo::CppCollectionPtr collPtr )
{
    //TODO, the problem is not resolved: more than one -I parameters is not useful to clang.
    collPtr->needClassNameList = filePtr->classNameList;

    unsigned int countArg = 0;
    const char* argv[50] = {};
    argv[0] = {"-std=c++14"};
    ELOG_DEBUG("argv[%d]=%s", countArg, argv[countArg]);
    countArg++;

    argv[countArg] = {"-x"};
    ELOG_DEBUG("argv[%d]=%s", countArg, argv[countArg]);
    countArg++;

    argv[countArg] = {"c++"};
    ELOG_DEBUG("argv[%d]=%s", countArg, argv[countArg]);
    countArg++;

    if(countArg < 50)
    {
        argv[countArg] = {"-Dlinux"};
        ELOG_DEBUG("argv[%d]=%s", countArg, argv[countArg]);
        countArg++;

        argv[countArg] = {"-D_STL_DISABLE_VERSION_CHECK=1"};
        ELOG_DEBUG("argv[%d]=%s", countArg, argv[countArg]);
        countArg++;
    }

    std::vector<EString> includeArgs;
    for (size_t i = 0; i < filePtr->incFilePathList.size(); ++i)
    {
        if (filePtr->incFilePathList[i].empty())
        {
            continue;
        }
        EString incStr = EString("-I") + filePtr->incFilePathList[i];
        includeArgs.push_back(incStr);
    }

    for (size_t i = 0; i < includeArgs.size() && countArg < 50; ++i)
    {
        argv[countArg] = includeArgs[i].data();
        ELOG_DEBUG("argv[%d]=%s", countArg, argv[countArg]);
        countArg++;
    }

    /*char tempSourceFileName[80];
    strcpy(tempSourceFileName, filePtr->fileName.data());
    argv[countArg] = tempSourceFileName;
    countArg++;
    
    ELOG_DEBUG("-----------overall argv=\n");
    for (int i = 0; i < 50; i++)
    {
        if (argv[i] != NULL)
        {
            ELOG_DEBUG("argv[%d]=%s", i, argv[i]);
        }
    }*/


    int argc=countArg;

    CXIndex index = clang_createIndex(0, 0);
    
    //CXTranslationUnit unit = Parse(index, file, argc, argv);
    //ע�⣬argv��������һ��Ԫ��Ӧ���� NULL���Ա������Ľ���
    //����argc�Ǳ��봫��ģ�����������ʾ�����0�ǿ��Եģ���ʵ����������argc�Ǳ���ġ�
    //source file �ǲ���Ҫ������argv�����еġ�
    CXTranslationUnit unit = clang_parseTranslationUnit(
				index,
				filePtr->fileName.data(), 
                argv, 
                argc,
				nullptr, 
                0,
				CXTranslationUnit_None);

    // LOG_DEBUG("filePtr->fileName={}", filePtr->fileName.toLocal8Bit().data());

	if (unit == nullptr)
	{
        ELOG_ERROR("Unable to parse translation unit. Quitting.");
        return;
	}
	
    unsigned diagnostics = clang_getNumDiagnostics(unit);

	if (diagnostics != 0)
	{
        ELOG_DEBUG("> Diagnostics:");

		for (int i = 0; i != diagnostics; ++i)
		{
			CXDiagnostic diag = clang_getDiagnostic(unit, i);
            CXString strDiag = clang_formatDiagnostic( diag, clang_defaultDiagnosticDisplayOptions());
            // ELOG_DEBUG(">>>%s", (const char*)strDiag.data);
		}
	}

    CXCursor cursor = clang_getTranslationUnitCursor(unit);

    // ELOG_DEBUG("comment=%s", CXStringToEString(clang_Cursor_getRawCommentText(cursor)).data());
    // std::string infor;
	unsigned visitReturn = clang_visitChildren(cursor, ClangFunction::callBackFile, collPtr.get());

    for (std::map<EString, CppInfo::ClassPtr>::const_iterator it = collPtr->mapClassPtr.begin();
         it != collPtr->mapClassPtr.end(); ++it)
    {
        CppInfo::ClassPtr c = it->second;
        EStringList pnList;
        fillClassParentNameList(c, collPtr, pnList);
        //clear the repeat parent name
        std::map<EString, int> tempMap;
        for (size_t i = 0; i < pnList.size(); ++i)
        {
            tempMap[pnList[i]] = static_cast<int>(i);
        }
        pnList.clear();
        for (std::map<EString, int>::const_iterator tempIt = tempMap.begin();
             tempIt != tempMap.end(); ++tempIt)
        {
            pnList.push_back(tempIt->first);
        }

        c->parentNameList = pnList;
    }


    if (collPtr->listClassPtr.size() == 0)
    {
        ELOG_DEBUG("Last class name=null");
    }
    else
    {
        ELOG_DEBUG("Last class name=%s", collPtr->listClassPtr[collPtr->listClassPtr.size() - 1]->name.data());
    }
    if(collPtr->needClassNameList.size() == 0 && collPtr->listClassPtr.size() > 0)
    {
        collPtr->needClassNameList.push_back(
                collPtr->listClassPtr[collPtr->listClassPtr.size()-1]->name
                );
    }
    // std::cout<<"visitReturn="<<visitReturn<<"\n";
    // std::cout<<"Enum break="<<CXChildVisit_Break<<"\n";
    // std::cout<<"Enum Continue="<<CXChildVisit_Continue<<"\n";
    // std::cout<<"Enum Recurse="<<CXChildVisit_Recurse<<"\n";

    //remove classes that name != filePtr->classNameList
    // for(QMap<EString, CppInfo::ClassPtr>::iterator it = collPtr->mapClassPtr.begin();
            // it != collPtr->mapClassPtr.begin();
            // it++)
    // {
        // EString name = it.key();
        // bool ifClassNameContains = false;
        // for(int i = 0 ; i < filePtr->classNameList.size(); i++)
        // {
           // if(filePtr->classNameList[i].contains(name))
           // {
               // ifClassNameContains = true;
               // break;
           // }
        // }
    // }


}

CppInfo::ClassPtr ClangFunction::cursorToClassPtr(CXCursor cursor)
{
    s_memberIndex = 0;   // 每个类重新开始计数

    CppInfo::ClassPtr newClass(new CppInfo::Class);
    newClass->name = getCursorFullName(cursor);

    newClass->description += CXStringToEString(clang_Cursor_getRawCommentText(cursor));
    // ELOG_DEBUG("newClass->name=%s", newClass->name.data());

    newClass->ifPureVirtual = clang_CXXRecord_isAbstract(cursor);
    clang_visitChildren(cursor, ClangFunction::callBackClass, newClass.get());
    return newClass;
}

CppInfo::FunctionPtr ClangFunction::cursorToFunctionPtr(CXCursor cursor)
{
    CppInfo::FunctionPtr funPtr(new CppInfo::Function);

	CXType type = clang_getCursorType(cursor);

    //parser::GetFile(cursor), parser::GetFullName(cursor));
    EString fileName = ClangFunction::getCursorFile(cursor);
    EString fullName = ClangFunction::getCursorFullName(cursor);
	//f.Name = parser::Convert(clang_getCursorSpelling(cursor));
    EString functionName = ClangFunction::CXStringToEString(clang_getCursorSpelling(cursor));
    funPtr->name = functionName;


    funPtr->ifPureVirtual = clang_CXXMethod_isPureVirtual(cursor);
    

	int num_args = clang_Cursor_getNumArguments(cursor);

	for (int i = 0; i < num_args; ++i)
	{
        CppInfo::VariablePtr variPtr(new CppInfo::Variable);
        funPtr->parameterList.push_back(variPtr);

		CXCursor arg_cursor = clang_Cursor_getArgument(cursor, i);
        EString argName = ClangFunction::CXStringToEString(clang_getCursorSpelling(arg_cursor));

        variPtr->name = argName;

        if(argName.empty())
        {
            argName = "nameless";
        }

		CXType arg_type = clang_getArgType(type, i);
        EString argType = ClangFunction::getCXTypeName(arg_type);

        variPtr->typeName = argType;
	}

    EString returnType = ClangFunction::getCXTypeName(clang_getResultType(type));

    funPtr->returnType = returnType;

    // 头文件文档注释 → 双语说明(与属性同规则; 无注释为空串 ⇒ UI 不显示 "?")
    EString rawComment = ClangFunction::CXStringToEString(clang_Cursor_getRawCommentText(cursor));
    if (!rawComment.empty())
    {
        CommentParseResult info = parseComment(rawComment);
        funPtr->description = info.descZh;
        funPtr->descriptionEN = info.descEN;
        funPtr->nameCN = info.nameCN;
    }

	return funPtr;
}

CppInfo::VariablePtr ClangFunction::cursorToVariablePtr(CXCursor cursor)
{
    CppInfo::VariablePtr varPtr(new CppInfo::Variable);
	varPtr->name = ClangFunction::CXStringToEString(clang_getCursorSpelling(cursor));
    varPtr->typeName = ClangFunction::getCXTypeName(clang_getCursorType(cursor));

    // Extract comment for @editable tag and description
    EString rawComment = ClangFunction::CXStringToEString(clang_Cursor_getRawCommentText(cursor));
    if (!rawComment.empty())
    {
        // 逐行 trim + 折叠行内空格 + 丢空行, \n 连接(多行注释保留分段, 供属性 tooltip 按行显示)
        CommentParseResult info = parseComment(rawComment);
        varPtr->description = info.descZh;
        varPtr->descriptionEN = info.descEN;
        varPtr->nameCN = info.nameCN;
        if (info.ifReadOnly)
            varPtr->ifReadOnly = true;
    }

    return varPtr;
}

// Temp struct �ṹ�����ڴ洢ö����Ϣ, 
struct ClangFunction_EnumInfo {
    std::string name;
    std::map<std::string, int> members;

    void print() const {
        std::cout << "Enum Name: " << name << "\n";
        for (const auto& [key, value] : members) {
            std::cout << "  Member: " << key << ", Value: " << value << "\n";
        }
    }
};

CppInfo::EnumPtr ClangFunction::cursorToEnumPtr(CXCursor cursor)
{
    ClangFunction_EnumInfo enumInfo;
    enumInfo.name = clang_getCString(clang_getCursorSpelling(cursor));

    // �����ӽڵ��Ի�ȡö�ٳ�Ա
    clang_visitChildren(cursor, [](CXCursor child, CXCursor /*parent*/, CXClientData data) -> CXChildVisitResult 
            {
            ClangFunction_EnumInfo* einfo = static_cast<ClangFunction_EnumInfo*>(data);
            if (child.kind == CXCursor_EnumConstantDecl) {
                einfo->members[std::string(clang_getCString(clang_getCursorSpelling(child)))] =
                    static_cast<int>(clang_getEnumConstantDeclValue(child));
            }
            return CXChildVisit_Recurse;
        }, &enumInfo);

    // enumInfo.print();

    CppInfo::EnumPtr enumPtr(new CppInfo::Enum);
    enumPtr->name = EString(enumInfo.name.c_str());
    for (const auto& [key, value] : enumInfo.members) 
    {
        EString typeName(key.c_str());
        enumPtr->typeList.push_back(typeName);
        enumPtr->valueList.push_back(value);
    }

    return enumPtr;
}

CXChildVisitResult ClangFunction::callBackFile(CXCursor cursor, CXCursor parent, CXClientData client_data)
{

    CppInfo::CppCollection* cppCollPtr = (CppInfo::CppCollection*)(client_data);
    CXCursorKind kind = clang_getCursorKind(cursor);

    if(kind == CXCursor_EnumDecl)
    {
        // ELOG_DEBUG("meet Enum");
        // CppInfo::EnumPtr enumPtr = cursorToEnumPtr(cursor);
        // cppCollPtr->listEnumPtr.push_back(enumPtr);
    }
    else if(kind == CXCursor_ClassDecl || kind == CXCursor_StructDecl)
    {

        CppInfo::ClassPtr newClass = ClangFunction::cursorToClassPtr(cursor);

        // EString commentStr = CXStringToEString(clang_Cursor_getRawCommentText(cursor));
        EString commentStr = CXStringToEString(clang_Cursor_getBriefCommentText(cursor));
        if(commentStr.empty() == false)
        {
            newClass->description = commentStr;
            // ELOG_DEBUG("comment=\n%s\nclass name=%s",commentStr.data(), newClass->name.data());
        }
        
        
        // if(cppCollPtr->needClassNameList.contains(newClass->name) )
        // if(EString::EStringListContains(
                    // cppCollPtr->needClassNameList,
                    // newClass->name))
        if(newClass->name.empty() == false)
        {
            // ELOG_DEBUG("newClass name=%s", newClass->name.data());
            cppCollPtr->mapClassPtr[newClass->name]=newClass;
            cppCollPtr->listClassPtr.push_back(newClass);
        }
    }
    else if(kind == CXCursor_FunctionDecl)
    {
        // std::cout<<"Function"<<"\n";
    }
    else
    {
    }

	return CXChildVisit_Recurse;
}

CXChildVisitResult ClangFunction::callBackClass(CXCursor cursor, CXCursor parent, CXClientData client_data)
{
    CppInfo::Class* newClass = (CppInfo::Class*)(client_data);

	// if (clang_getCXXAccessSpecifier(cursor) == CX_CXXPublic)
    CXCursorKind cursorKind = clang_getCursorKind(cursor);

    // 每个成员子节点统一递增,index 与头文件声明位置严格对应
    s_memberIndex++;
    int curIndex = s_memberIndex;

    if(cursorKind == CXCursor_CXXMethod)
    {
		if (clang_getCXXAccessSpecifier(cursor) == CX_CXXPublic)
        {
            CppInfo::FunctionPtr funPtr = cursorToFunctionPtr(cursor);
            funPtr->index = curIndex;
            newClass->functionList.push_back(funPtr);
        }
        // clang_CXXMethod_isStatic
        // std::cout<<newClass->name.toStdString()<<" CXCursor_Method"<<"\n";
    }
    else if(cursorKind == CXCursor_Constructor)
    {
		if (clang_getCXXAccessSpecifier(cursor) == CX_CXXPublic)
        {
            CppInfo::FunctionPtr funPtr = cursorToFunctionPtr(cursor);
            newClass->constructorList.push_back(funPtr);
        }
    }
    else if(cursorKind == CXCursor_Destructor)
    {
		if (clang_getCXXAccessSpecifier(cursor) == CX_CXXPublic)
        {
            CppInfo::FunctionPtr funPtr = cursorToFunctionPtr(cursor);
            newClass->destructorList.push_back(funPtr);
        }
    }
    else if(cursorKind == CXCursor_FieldDecl)
    {
        // std::cout<<newClass->name.toStdString()<<" CXCursor_FieldDecl"<<"\n";
        CppInfo::VariablePtr varPtr = cursorToVariablePtr(cursor);
        varPtr->index = curIndex;
        varPtr->accessLevel = toAccessLevel(clang_getCXXAccessSpecifier(cursor));
        newClass->variableList.push_back(varPtr);
    }
    else if(cursorKind == CXCursor_VarDecl)
    {
        // std::cout<<newClass->name.toStdString()<<" CXCursor_VarDecl"<<"\n";
        CppInfo::VariablePtr varPtr = cursorToVariablePtr(cursor);
        varPtr->index = curIndex;
        varPtr->accessLevel = toAccessLevel(clang_getCXXAccessSpecifier(cursor));
        newClass->variableList.push_back(varPtr);
    }
    else if(cursorKind == CXCursor_CXXBaseSpecifier)
    {
        EString baseClassName = ClangFunction::getCXTypeName(clang_getCursorType(cursor));
        newClass->parentNameList.push_back( baseClassName );
        // std::cout<<"callBackClass, cursorKind == CXCursor_CXXBaseSpecifier type="<<type.toStdString()<<"\n";
    }
    else if(cursorKind == CXCursor_EnumDecl)
    {
        // ELOG_DEBUG("meet Enum");
        CppInfo::EnumPtr enumPtr = cursorToEnumPtr(cursor);
        // enumPtr->name = newClass->name + "::" + enumPtr->name;
        newClass->enumList.push_back(enumPtr);
    }
    else
    {
    }

		// switch (clang_getCursorKind(cursor))
		// {
		// case CXCursor_CXXMethod:
		// case CXCursor_FieldDecl:
			// // c->Fields.push_back(GetFieldFromCursor(cursor));
			// break;
		// case CXCursor_VarDecl:
			// // c->StaticFields.push_back(GetFieldFromCursor(cursor));
			// break;
		// default:
			// break;
		// }
	return CXChildVisit_Continue;
}

void ClangFunction::fillClassParentNameList(CppInfo::ClassPtr classPtr, CppInfo::CppCollectionPtr coll, EStringList& pnList)
{
    for(int i = 0 ; i < classPtr->parentNameList.size(); i++)
    {
        EString pn = classPtr->parentNameList[i];
        pnList.push_back(pn);
        // if(coll->mapClassPtr.containj(pn))
        if(coll->mapClassPtr.find(pn) != coll->mapClassPtr.end())
        {
            CppInfo::ClassPtr parent = coll->mapClassPtr[pn];
            fillClassParentNameList(parent, coll, pnList);
        }
    }
}
