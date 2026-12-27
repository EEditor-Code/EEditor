#include "AutogenCodeGenerator.h"
#include "CppInfo.h"
#include <ECommonDefines.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <map>
#include <vector>

void AutogenCodeGenerator_pickLoopStr(size_t posStart, const EString& str, size_t& pos1, size_t& len, EString& result)
{
    size_t pos2 = 0;
    len = 0;
    
    pos1 = str.find("#LOOPSTA#", posStart);
    if (pos1 == EString::npos) return;

    pos2 = str.find("#LOOPEND#", pos1);
    if (pos2 == EString::npos) return;

    len = pos2 - pos1 + 9;

    result = EStringUtil::subStr(str, pos1, len);

    result = EStringUtil::replace(result, "#LOOPSTA#", "");
    result = EStringUtil::replace(result, "#LOOPEND#", "");
}

/**C++ 字符串字面量转义(注释文本进 "..." 用): \ → \\、\" → \"、换行 → \n(两字符)。
 * 不转义时, 注释里出现引号/反斜杠会生成编译不过的代码; 换行转义后运行时为多行文本(属性 tooltip 按行显示)。*/
static EString escapeCppLiteral(const EString& s)
{
    EString out;
    out.reserve(s.size() + 8);
    for (char c : s)
    {
        switch (c)
        {
            case '\\': out += "\\\\"; break;
            case '"':  out += "\\\""; break;
            case '\n': out += "\\n";  break;
            case '\r': break;
            default:   out += c;      break;
        }
    }
    return out;
}

AutogenCodeGenerator::AutogenCodeGenerator()
{
    this->fillTemplateStr_cpp();
    this->fillTemplateStr_h();
    this->fillTemplateStr_plugin();
}

AutogenCodeGenerator::~AutogenCodeGenerator()
{
}

bool AutogenCodeGenerator::isEVariantSupportedType(const EString& typeName)
{
    static const char* supported[] = {
        "int", "double", "bool", "long",
        "EVec2", "EVec3", "EVec4",
        "EColor", "EMatrix4x4",
        "EString",
        "EIntList",
        "EDoubleList",
        "EStringList",
        "EBoolList",
        // 文件信息(EFileInfo): EVariant 提供 EVariant(const EFileInfo&)/operator=(const EFileInfo&)/
        // to_EFileInfo(), 走 EVariant 正常路径(值语义, 同 ENodeRef)
        "EFileInfo",
        // 泛型值(EVariant): 属性直接拷贝 EVariant; 属性 typeName 输出为 "Variant"
        "EVariant",
        // 对象引用(ENodeRef): EVariant 提供 EVariant(const ENodeRef&)/operator=(const ENodeRef&)/
        // to_ENodeRef(), 生成模板按 value.to_ENodeRef()/赋值自动拼接
        "ENodeRef"
    };
    for (size_t i = 0; i < sizeof(supported) / sizeof(supported[0]); i++)
    {
        if (typeName == supported[i])
            return true;
    }
    return false;
}

bool AutogenCodeGenerator::isEnumTypeOfClass(const EString& typeName, const CppInfo::ClassPtr& c)
{
    for(int i = 0 ; i < c->enumList.size(); i++)
    {
        if(typeName == c->enumList[i]->name)
        {
            return true;
        }
    }
    return false;
}

bool AutogenCodeGenerator::isENodePtrType(const EString& typeName)
{
    // 仅类型名恰为 ENodePtr 才走节点指针通道(生成代码中按 EVariant 的 intptr_t 存取)。
    // 约定: 可被反射识别的节点指针变量必须在头文件中声明为 ENodePtr,
    // 反射不关心它实际指向哪个 ENode 派生类。
    return typeName == "ENodePtr";
}

void AutogenCodeGenerator::collectionToFiles(CppInfo::CppCollectionPtr collPtr, const EString& dirName)
{
    /**generate wrap class defines*/
    std::vector<CppInfo::ClassPtr> wrapCList;

    //loop collPtr an check if class is needed, then add parent class info, and add class to wrapCList
    for (std::map<EString, CppInfo::ClassPtr>::const_iterator it = collPtr->mapClassPtr.begin();
         it != collPtr->mapClassPtr.end(); ++it)
    {
        if(EStringUtil::listContains(collPtr->needClassNameList, it->first) == false)
        {
            continue;
        }

        CppInfo::ClassPtr c = it->second;

        //fill groupName
        for (int i=0; i<c->variableList.size(); i++) 
        {
            c->variableList[i]->userData = c->name;
        }

        for (int i=0; i<c->functionList.size(); i++) 
        {
            c->functionList[i]->userData = c->name;
        }
    //
        EStringList parentNameList;
        for(int i =0 ; i < c->parentNameList.size(); i++)
        {
            // if(collPtr->mapClassPtr.contains(c->parentNameList[i]))
            if(collPtr->mapClassPtr.find(c->parentNameList[i]) != collPtr->mapClassPtr.end())
            {
                parentNameList.push_back(c->parentNameList[i]);
                //copy parent's vars and funs to this class
                CppInfo::ClassPtr parent = collPtr->mapClassPtr[c->parentNameList[i]];
                // this->copyParentClassToClass(parent, c);
                //TODO:? 
                //Is it possible that up two lines are droped because:
                //When a parent ENode class is also compiled with autgen code,
                //then child ENode class is constructed and parent is constructed implict.
                //And it is the same ENodeMetae for child and parent
            }
        }

        c->parentNameList = parentNameList;

        CppInfo::ClassPtr newC = this->classToWrapClass(c);

        wrapCList.push_back(newC);
    }

    for(int i = 0; i < wrapCList.size(); i++)
    {
        EString fileName = wrapCList[i]->name;

        EString fileNameCpp = fileName + "_autogen.hpp";
        this->classToFile_cpp(wrapCList[i], dirName+"/"+fileNameCpp);

        EString fileNameH = fileName + "_autogen.h";
        this->classToFile_h(wrapCList[i], dirName+"/"+fileNameH);

        EString fileNameHppPlugin = fileName + "_plugin_autogen.hpp";
        this->classToFilePluginRegist_hpp(wrapCList[i], dirName+"/"+fileNameHppPlugin);
    }
}



CppInfo::ClassPtr AutogenCodeGenerator::classToWrapClass(CppInfo::ClassPtr oldC  )
{
    CppInfo::ClassPtr newC(new CppInfo::Class);

    newC->name = oldC->name;
    newC->description = oldC->description;
    newC->parentNameList = oldC->parentNameList;
    newC->constructorList = oldC->constructorList;
    newC->destructorList = oldC->destructorList;
    newC->ifPureVirtual = oldC->ifPureVirtual; 
    newC->userData = oldC->userData;

    for(int i = 0; i < oldC->functionList.size(); i++)
    {
        CppInfo::FunctionPtr fun = oldC->functionList[i];
        if(EStringUtil::left(fun->name, 3) == "ui_"
            || EStringUtil::left(fun->name, 6) == "OnSet_"
            || EStringUtil::left(fun->name, 6) == "OnGet_")
        {
            newC->functionList.push_back(fun);
        }
    }

    for(int i = 0; i < oldC->variableList.size(); i++)
    {
        CppInfo::VariablePtr var = oldC->variableList[i];
        if(EStringUtil::left(var->name, 3) == "ui_")
        {
            //ui_ 变量规则:非 private;类型受 EVariant 支持(白名单或本类枚举),
            //或类型名恰为 ENodePtr(节点指针, 生成代码中按 intptr_t 处理),否则跳过并告警
            if (var->accessLevel == CppInfo::AccessPrivate)
            {
                ELOG_ERROR("ui_ variable \"%s\" (%s) skipped: private",
                        var->name.data(), var->typeName.data());
                continue;
            }
            if (AutogenCodeGenerator::isEVariantSupportedType(var->typeName)
                || AutogenCodeGenerator::isEnumTypeOfClass(var->typeName, oldC))
            {
                newC->variableList.push_back(var);
                continue;
            }
            if (AutogenCodeGenerator::isENodePtrType(var->typeName))
            {
                newC->variableList.push_back(var);
                continue;
            }
            ELOG_ERROR("ui_ variable \"%s\" (%s) skipped: type not supported by EVariant "
                       "(node pointers must be declared as ENodePtr)",
                    var->name.data(), var->typeName.data());
            continue;
        }
        else if(EStringUtil::left(var->name, 2) == "m_" && (var->accessLevel != CppInfo::AccessPrivate)
                 && AutogenCodeGenerator::isEVariantSupportedType(var->typeName)
            )
        {
            newC->variableList.push_back(var);
        }
    }

    for(int i = 0; i < oldC->enumList.size(); i++)
    {
        CppInfo::EnumPtr var = oldC->enumList[i];
        newC->enumList.push_back(var);
    }

    // 按头文件声明顺序(index)排序,配合 classToFile_cpp 的归并遍历,
    // 使生成的代码中函数与变量的排列顺序与 ENode 头文件保持一致
    std::sort(newC->functionList.begin(), newC->functionList.end(),
            [](const CppInfo::FunctionPtr& a, const CppInfo::FunctionPtr& b)
            { return a->index < b->index; });
    std::sort(newC->variableList.begin(), newC->variableList.end(),
            [](const CppInfo::VariablePtr& a, const CppInfo::VariablePtr& b)
            { return a->index < b->index; });

    return newC;
}

void AutogenCodeGenerator::copyParentClassToClass(CppInfo::ClassPtr parent, CppInfo::ClassPtr c)
{

    for (int i = static_cast<int>(parent->variableList.size()) - 1; i >= 0; --i)
    {
        //userData is used to represent group name
        parent->variableList[i]->userData = parent->name;

        c->variableList.insert(
                c->variableList.begin(),
                parent->variableList[i]
                );
    }

    for (int i = static_cast<int>(parent->functionList.size()) - 1; i >= 0; --i)
    {
        parent->functionList[i]->userData = parent->name;

        c->functionList.insert(
                c->functionList.begin(),
                parent->functionList[i]
                );
    }

    for (int i = static_cast<int>(parent->enumList.size()) - 1; i >= 0; --i)
    {
        c->enumList.insert(
                c->enumList.begin(),
                parent->enumList[i]
                );
    }
}

void AutogenCodeGenerator::classToFile_cpp(CppInfo::ClassPtr c, const EString& fileName)
{
    std::ofstream file(fileName.data());
    if (!file)
    {
        ELOG_ERROR("Failed to open file %s", fileName.data());
        return;
    }

    // EString content = this->m_templateStr;
    // EString content = classPtr->getStrForDebug();
    EString content;
    // content += classPtr->getStrForDebug();
    this->addWrapClassPrintInfoStr(c, content);

    this->replaceTemplateInclude(this->m_templateInclude, c, content);

    // Check if any variable is protected for accessor generation
    bool hasProtected = false;
    for (int i = 0; i < c->variableList.size(); i++)
    {
        if (c->variableList[i]->accessLevel == CppInfo::AccessProtected)
        {
            hasProtected = true;
            break;
        }
    }
    if (hasProtected)
    {
        content += m_templateAccessor;
    }

    //按头文件声明顺序(index)归并遍历函数与变量,使生成代码中成员排列顺序与 ENode 头文件一致
    //loop member functions for "ENodeInPlugin_MemberFun_ui_testAdd"
    //loop member var for "ENodeInPlugin_OnSet_ui_testDouble"
    size_t iFun = 0, iVar = 0;
    while (iFun < c->functionList.size() || iVar < c->variableList.size())
    {
        bool takeFun = (iFun < c->functionList.size())
                && (iVar >= c->variableList.size()
                    || c->functionList[iFun]->index <= c->variableList[iVar]->index);
        if (takeFun)
        {
            CppInfo::FunctionPtr fun = c->functionList[iFun];
            if (EStringUtil::left(fun->name, 3) != "ui_")
            {
                iFun++;
                continue;
            }
            this->replaceTemplateMemberFun(this->m_templateMemberFunction, c, fun, content);
            iFun++;
        }
        else
        {
            this->replaceMemberVarBlock(c, c->variableList[iVar], content);
            iVar++;
        }
    }
    

    this->replaceTemplateCreateMetaFunction(this->m_templateCreateMetaFunction, c, content);
    this->replaceTemplateConstructFunction(this->m_templateConstructFunction, c, content);

    file << content.data() << std::endl;

    file.close();
}

void AutogenCodeGenerator::addWrapClassPrintInfoStr(CppInfo::ClassPtr c, EString& content)
{
    EString temp = c->getStrForDebug();
    temp.insert(0, "//");
    temp = EStringUtil::replace(temp, "\n", "\n//");

    content += temp;
}

void AutogenCodeGenerator::replaceTemplateInclude(const EString& templateStr, CppInfo::ClassPtr c, EString& content)
{
    EString temp = templateStr;
    temp = EStringUtil::replace(temp, "#ENodeName#", c->name.data());
    content += temp;
}

void AutogenCodeGenerator::replaceTemplateMemberFun(const EString& templateStr, CppInfo::ClassPtr c, CppInfo::FunctionPtr fun, EString& content)
{
    EString temp = templateStr;

        //replace class name and function name
        temp = EStringUtil::replace(temp, "#ENodeName#", c->name.data());
        temp = EStringUtil::replace(temp, "#MemberFunName#", fun->name.data());
        temp = EStringUtil::replace(temp, "#MemberFunReturnType#", fun->returnType.data());
        temp = EStringUtil::replace(temp, "#MemberFunGroupName#", fun->userData.data());
        temp = EStringUtil::replace(temp, "#MemberFunIndex#", std::to_string(fun->index).data());
        temp = EStringUtil::replace(temp, "#MemberFunDescription#", escapeCppLiteral(fun->description));
        temp = EStringUtil::replace(temp, "#MemberFunDescriptionEN#", escapeCppLiteral(fun->descriptionEN));
        temp = EStringUtil::replace(temp, "#MemberFunNameCN#", escapeCppLiteral(fun->nameCN));
        EString returnAssign;
        if (!fun->returnType.empty() && fun->returnType != "void")
        {
            returnAssign = "if (valueReturn != nullptr) *valueReturn = ";
        }
        temp = EStringUtil::replace(temp, "#MemberFunReturnAssign#", returnAssign.data());

        size_t pos1 = 0;
        size_t pos2 = 0;
        size_t len = 0;
        while (pos1 != EString::npos && pos2 != EString::npos)
        {
            size_t posStart = 0;

            pos1 = temp.find("#LOOPSTA#", posStart);
            if (pos1 == EString::npos) break;
            pos2 = temp.find("#LOOPEND#", pos1);
            if (pos2 == EString::npos) break;

            len = pos2 - pos1 + 9;

            EString loopStr = EStringUtil::subStr(temp, pos1, len);
            loopStr = EStringUtil::replace(loopStr, "#LOOPSTA#", "");
            loopStr = EStringUtil::replace(loopStr, "#LOOPEND#", "");

            EString loopStrSum;
            for (int j = 0; j < fun->parameterList.size(); j++)
            {
                EString loopStrTemp = loopStr;

                loopStrTemp = EStringUtil::replace(loopStrTemp, "#i#", std::to_string(j).data());
                loopStrTemp = EStringUtil::replace(loopStrTemp, "#parameterType#", fun->parameterList[j]->typeName.data());
                loopStrTemp = EStringUtil::replace(loopStrTemp, "#parameterName#", fun->parameterList[j]->name.data());

                /*if (loopStrTemp.right(1) == ";")
                {
                    loopStrTemp += "\n";
                }
                else */
                if (EStringUtil::right(loopStrTemp, 1) == ",")
                {
                    if ((j < fun->parameterList.size() - 1))
                    {
                        loopStrTemp += "\n";
                    }
                    else
                    {
                        loopStrTemp.erase(loopStrTemp.size() - 1);
                        loopStrTemp += "\n";
                    }

                }

                loopStrSum += loopStrTemp;
            }
            temp.replace(pos1, len, loopStrSum.data());
        }

        content += temp;
}

void AutogenCodeGenerator::replaceTemplateMemberVar(const EString& templateStr, CppInfo::ClassPtr c, CppInfo::VariablePtr var, EString& content)
{
    EString temp = templateStr;

    //charge if var is enum
    bool ifEnum = false;
    EString fillEnumNames = "";
    for(int i = 0 ; i < c->enumList.size(); i++)
    {
        if(var->typeName == c->enumList[i]->name)
        {
            ifEnum = true;
            CppInfo::EnumPtr enumPtr = c->enumList[i];
            for(int j = 0 ; j < enumPtr->typeList.size(); j++)
            {
                EString temp = "prop->enumNames[";
                temp += std::to_string(enumPtr->valueList[j]);
                temp += "]=\"";
                temp += enumPtr->typeList[j];
                temp += "\";";
                fillEnumNames += temp;
            }
            break;
        }
    }
    
    //replace class name and function name
    temp = EStringUtil::replace(temp, "#ENodeName#", c->name.data());
    temp = EStringUtil::replace(temp, "#MemberVarName#", var->name.data());
    temp = EStringUtil::replace(temp, "#MemberVarGroupName#", var->userData.data());
    temp = EStringUtil::replace(temp, "#MemberVarDescription#", escapeCppLiteral(var->description));
    temp = EStringUtil::replace(temp, "#MemberVarDescriptionEN#", escapeCppLiteral(var->descriptionEN));
    temp = EStringUtil::replace(temp, "#MemberVarNameCN#", escapeCppLiteral(var->nameCN));
    temp = EStringUtil::replace(temp, "#MEMBER_IF_READ_ONLY#", var->ifReadOnly ? "true" : "false");
    temp = EStringUtil::replace(temp, "#MemberVarIndex#", std::to_string(var->index).data());

    // 成员访问表达式(非 protected:nodeSubPtr->ui_xxx;protected:accessor 表达式)
    EString accessExpr;
    if (var->accessLevel == CppInfo::AccessProtected)
    {
        accessExpr = "nodeSubPtr->*_autogenGetMember(_Tag_";
        accessExpr += c->name;
        accessExpr += "_";
        accessExpr += var->name;
        accessExpr += "{})";
    }
    else
    {
        accessExpr = "nodeSubPtr->";
        accessExpr += var->name;
    }
    temp = EStringUtil::replace(temp, "#MEMBER_VAR_VALUE_ACCESS#", accessExpr.data());

    // ENodePtr 节点指针: typeName 用声明类型 ENodePtr, value 初始化直接赋 ENodePtr
    // (走 EVariant::operator=(const ENodePtr&); ENodePtr 固定走指针通道,
    //  不要把它加入 isEVariantSupportedType 白名单)
    EString memberVarType = var->typeName;
    EString initExpr = accessExpr;
    temp = EStringUtil::replace(temp, "#MEMBER_VAR_VALUE_INIT#", initExpr.data());
    // accessor tag 的成员指针类型必须用真实类型(如 ENodePtr)
    temp = EStringUtil::replace(temp, "#MemberVarRealType#", var->typeName.data());

    if(ifEnum)
    {
        temp = EStringUtil::replace(temp, "#PROP_IS_ENUM#", "true");
        temp = EStringUtil::replace(temp, "#MemberVarType#", "int");
        temp = EStringUtil::replace(temp, "#FILL_ENUM_NAMES#", fillEnumNames.data());
        EString converter = "(";
        converter += var->userData;
        converter += "::";
        converter += var->typeName;
        converter += ")";
        temp = EStringUtil::replace(temp, "#MemberVarTypeConverter#", converter.data());
    }
    else
    {
        temp = EStringUtil::replace(temp, "#PROP_IS_ENUM#", "false");
        temp = EStringUtil::replace(temp, "#MemberVarType#", memberVarType.data());
        temp = EStringUtil::replace(temp, "#FILL_ENUM_NAMES#", "//");
        temp = EStringUtil::replace(temp, "#MemberVarTypeConverter#", "");
    }
    // 属性元数据 typeName: EVariant 成员输出为 "Variant"(其余同成员声明类型)
    const EString propTypeName = ifEnum ? EString("int")
        : (var->typeName == "EVariant" ? EString("Variant") : memberVarType);
    temp = EStringUtil::replace(temp, "#PROP_TYPE_NAME#", propTypeName.data());
    //#ENodeName#_OnSet_#MemberVarName#
    EString tempFunName = EString("OnSet_") + var->name;

    

    //search functionlist to find tempFunName
   /* bool tempIfFound=false;
    for (int i = 0; i < c->functionList.size(); i++)
    {
        CppInfo::FunctionPtr fun = c->functionList[i];
        if (fun->name == tempFunName)
        {
            tempIfFound = true;
            break;
        }
    }
    if (tempIfFound == false)
    {
        temp.replace(
                (c->name+"_OnSet_"+ var->name).data(), 
                "nullptr");
    }*/

    //#ENodeName#_OnGet_#MemberVarName#
    /*tempFunName = EString("OnGet_") + var->name;
    tempIfFound=false;
    for (int i = 0; i < c->functionList.size(); i++)
    {
        CppInfo::FunctionPtr fun = c->functionList[i];
        if (fun->name == tempFunName)
        {
            tempIfFound = true;
            break;
        }
    }
    if (tempIfFound == false)
    {
        temp.replace(
                (c->name + "_OnGet_" + var->name).data(),
                "nullptr");
    }*/

    content += temp;
}

void AutogenCodeGenerator::replaceMemberVarBlock(CppInfo::ClassPtr c, CppInfo::VariablePtr var, EString& content)
{
    //loop member var for "ENodeInPlugin_OnSet_ui_testDouble"

    // ENodePtr 节点指针变量:不调用用户 OnSet_/OnGet_ 回调(参数类型无法从模板确定),
    // 直接生成指针专用 OnSet/OnGet(按 intptr_t 存取);protected 仍先生成 accessor tag
    if (AutogenCodeGenerator::isENodePtrType(var->typeName))
    {
        if (var->accessLevel == CppInfo::AccessProtected)
        {
            this->replaceTemplateMemberVar(
                    this->m_templateAccessorTag
                    , c
                    , var
                    , content
                    );
        }
        this->replaceTemplateMemberVar(
                this->m_templateMemberValueSetFun_ptr
                , c
                , var
                , content
                );
        this->replaceTemplateMemberVar(
                this->m_templateMemberValueGetFun_ptr
                , c
                , var
                , content
                );
        return;
    }

    // EVariant 泛型值变量: 值本身就是 EVariant, 直接整体拷贝赋值/取值
    // (没有 to_EVariant() 之类访问器); 不调用用户 OnSet_/OnGet_ 回调。
    if (var->typeName == "EVariant")
    {
        if (var->accessLevel == CppInfo::AccessProtected)
        {
            this->replaceTemplateMemberVar(
                    this->m_templateAccessorTag
                    , c
                    , var
                    , content
                    );
        }
        this->replaceTemplateMemberVar(
                this->m_templateMemberValueSetFun_variant
                , c
                , var
                , content
                );
        this->replaceTemplateMemberVar(
                var->accessLevel == CppInfo::AccessProtected
                    ? this->m_templateMemberValueGetFun_default_protected
                    : this->m_templateMemberValueGetFun_default
                , c
                , var
                , content
                );
        return;
    }

    //if there are no one OnSet function of this var, then skip;
    EString tempFunName = EString("OnSet_") + var->name;
    //search functionlist to find tempFunName
    bool ifHasOnSetFunction = false;
    for (int j = 0; j < c->functionList.size(); j++)
    {
        CppInfo::FunctionPtr fun = c->functionList[j];
        if (fun->name == tempFunName)
        {
            ifHasOnSetFunction = true;
            break;
        }
    }

    // Emit accessor tag for protected variables
    if (var->accessLevel == CppInfo::AccessProtected)
    {
        this->replaceTemplateMemberVar(
                this->m_templateAccessorTag
                , c
                , var
                , content
                );
    }

    if(ifHasOnSetFunction)
    {
        this->replaceTemplateMemberVar(
                this->m_templateMemberValueSetFun
                , c
                , var
                , content
                );
    }
    else if(var->accessLevel == CppInfo::AccessProtected)
    {
        this->replaceTemplateMemberVar(
                this->m_templateMemberValueSetFun_default_protected
                , c
                , var
                , content
                );
    }
    else
    {
        this->replaceTemplateMemberVar(
                this->m_templateMemberValueSetFun_default
                , c
                , var
                , content
                );
    }


    tempFunName = EString("OnGet_") + var->name;
    bool ifHasOnGetFunction = false;
    for (int j = 0; j < c->functionList.size(); j++)
    {
        CppInfo::FunctionPtr fun = c->functionList[j];
        if (fun->name == tempFunName)
        {
            ifHasOnGetFunction = true;
            break;
        }
    }

    if(ifHasOnGetFunction)
    {
        this->replaceTemplateMemberVar(
                this->m_templateMemberValueGetFun
                , c
                , var
                , content);
    }
    else if(var->accessLevel == CppInfo::AccessProtected)
    {
        this->replaceTemplateMemberVar(
                this->m_templateMemberValueGetFun_default_protected
                , c
                , var
                , content);
    }
    else
    {
        this->replaceTemplateMemberVar(
                this->m_templateMemberValueGetFun_default
                , c
                , var
                , content);
    }
}

void AutogenCodeGenerator::replaceTemplateCreateMetaFunction(const EString& templateStr, CppInfo::ClassPtr c, EString& content)
{
    EString temp = templateStr;
    temp = EStringUtil::replace(temp, "#ENodeName#", c->name.data());
    temp = EStringUtil::replace(temp, "#ENodeDescription#", escapeCppLiteral(c->description));

    {
        //handle member functions

        size_t pos1 = 0;
        size_t pos2 = 0;
        size_t len = 0;
        size_t posStart = 0;

        pos1 = temp.find("#LOOPSTA_MEMBER_FUN#", posStart);
        pos2 = temp.find("#LOOPEND_MEMBER_FUN#", pos1);

        if (pos1 != EString::npos && pos2 != EString::npos)
        {
            len = pos2 - pos1 + EString("#LOOPEND_MEMBER_FUN#").size();
            EString loopStr = EStringUtil::subStr(temp, pos1, len);

            loopStr = EStringUtil::replace(loopStr, "#LOOPSTA_MEMBER_FUN#", "");
            loopStr = EStringUtil::replace(loopStr, "#LOOPEND_MEMBER_FUN#", "");

            EString contentTemp;
            for (int i = 0; i < c->functionList.size(); i++)
            {
                CppInfo::FunctionPtr fun = c->functionList[i];
                if (EStringUtil::left(fun->name, 3) != "ui_")
                {
                    continue;
                }
                this->replaceTemplateMemberFun(loopStr, c, fun, contentTemp);
            }
            temp.replace(pos1, len, contentTemp.data());
        }
    }

    {
        //handle member vars
        size_t pos1 = 0;
        size_t pos2 = 0;
        size_t len = 0;
        size_t posStart = 0;

        pos1 = temp.find("#LOOPSTA_MEMBER_VAR#", posStart);
        pos2 = temp.find("#LOOPEND_MEMBER_VAR#", pos1);

        if (pos1 != EString::npos && pos2 != EString::npos)
        {
            len = pos2 - pos1 + EString("#LOOPEND_MEMBER_VAR#").size();
            EString loopStr = EStringUtil::subStr(temp, pos1, len);

            loopStr = EStringUtil::replace(loopStr, "#LOOPSTA_MEMBER_VAR#", "");
            loopStr = EStringUtil::replace(loopStr, "#LOOPEND_MEMBER_VAR#", "");

            EString contentTemp;
            for (int i = 0; i < c->variableList.size(); i++)
            {
                CppInfo::VariablePtr var = c->variableList[i];
                this->replaceTemplateMemberVar(loopStr, c, var, contentTemp);
            }
            temp.replace(pos1, len, contentTemp.data());
        }

        content += temp;
    }
}

void AutogenCodeGenerator::replaceTemplateConstructFunction(const EString& templateStr, CppInfo::ClassPtr c, EString& content)
{
    EString temp = templateStr;
    temp = EStringUtil::replace(temp, "#ENodeName#", c->name.data());
    content += temp;
}

void AutogenCodeGenerator::replaceTemplateFactoryFunction(const EString& templateStr, CppInfo::ClassPtr c, EString& content)
{
    EString temp = templateStr;
    temp = EStringUtil::replace(temp, "#ENodeName#", c->name.data());
    content += temp;
}

void AutogenCodeGenerator::replaceTemplateRegistPluginFunction(const EString& templateStr, CppInfo::ClassPtr c, EString& content)
{
    EString temp = templateStr;
    temp = EStringUtil::replace(temp, "#ENodeName#", c->name.data());
    temp = EStringUtil::replace(temp, "#ENodeDescription#", escapeCppLiteral(c->description));
    // 父类链: clang 解析的完整祖先名列表(如 E3DNode,E3DPointCloud,ENode,Referenced),
    // 生成 std::vector<std::string> 初始化列表; 供运行时 is-a 判定(EManager::isTypeOf)
    EString parentNames = "{}";
    if (!c->parentNameList.empty())
    {
        parentNames = "{";
        for (size_t i = 0; i < c->parentNameList.size(); ++i)
        {
            parentNames += "\"" + c->parentNameList[i] + "\"";
            if (i + 1 < c->parentNameList.size())
            {
                parentNames += ", ";
            }
        }
        parentNames += "}";
    }
    temp = EStringUtil::replace(temp, "#ENodeParentNames#", parentNames.data());
    content += temp;
}

void AutogenCodeGenerator::replaceTemplateEnd(const EString& templateStr, CppInfo::ClassPtr c, EString& content)
{
    EString temp = templateStr;
    temp = EStringUtil::replace(temp, "#ENodeName#", c->name.data());
    content += temp;
}

void AutogenCodeGenerator::fillTemplateStr_cpp()
{
    const char* strData0_accessor = R"(
template<typename Tag, typename Tag::type M>
struct _AutogenAccessor {
    friend typename Tag::type _autogenGetMember(Tag) { return M; }
};
)";

    const char* strData0_tag = R"(
struct _Tag_#ENodeName#_#MemberVarName# { using type = #MemberVarRealType# #ENodeName#::*; };
#MemberVarRealType# #ENodeName#::* _autogenGetMember(_Tag_#ENodeName#_#MemberVarName#);
template struct _AutogenAccessor<_Tag_#ENodeName#_#MemberVarName#, &#ENodeName#::#MemberVarName#>;
)";

    const char* strData1 = R"(
#include <ECommonDefines.h>
#include <Node/ENode.h>
#include <Node/ENodeMeta.h>
#include <type_traits>
#include <utility>
//#include <#ENodeName#.h>
//#include <Autogen/#ENodeName#_autogen.h>
    )";

    // const char* strData2 = "\
// class #ENodeName#_MemberFun_#MemberFunName# : public ENodeMetaFunction\
// {\
// virtual void callInternal(intptr_t nodePtr, ... )\
// ";

// {\n\
// va_list args;\n\

             // va_start(args, nodePtr);\n\


             // EVariant* valueReturn = va_arg(args, EVariant*);
// #LOOPSTA#    EVariant* value_#parameterName# = va_arg(args, EVariant*);
// #LOOPEND#

             // #ENodeName#* nodeSubPtr = (#ENodeName#*)this->getOwner();
                 // nodeSubPtr->#MemberFunName#(
// #LOOPSTA#                  value_#parameterName#->to_#parameterType#(),#LOOPEND#
                      // );

             // va_end(args);
         // }
// };

    const char* strData2 = R"(
/**class member functions*/
class #ENodeName#_MemberFun_#MemberFunName# : public ENodeMetaFunction
{
         virtual void callInternal(intptr_t nodePtr, ... )
         {
             va_list args;
             va_start(args, nodePtr);

             EVariant* valueReturn = va_arg(args, EVariant*);
            #LOOPSTA#    
            EVariant* value_#parameterName# = va_arg(args, EVariant*);
            #LOOPEND#

             #ENodeName#* nodeSubPtr = (#ENodeName#*)this->getOwner();
             #MemberFunReturnAssign#nodeSubPtr->#MemberFunName#(
                    #LOOPSTA#                  
                        value_#parameterName#->to_#parameterType#(),#LOOPEND#
                      );

             va_end(args);
         }
};
    )";

    const char* strData3 = R"(
/**class set property functions*/
void #ENodeName#_OnSet_#MemberVarName#(intptr_t owner, const EVariant& value)
{
    #ENodeName#* nodeSubPtr = (#ENodeName#*)owner;
    nodeSubPtr->#MemberVarName# = #MemberVarTypeConverter#value.to_#MemberVarType#();
    nodeSubPtr->OnSet_#MemberVarName#(#MemberVarTypeConverter#value.to_#MemberVarType#());
}
)";

    const char* strData3_3 = R"(
/**class set property functions*/
void #ENodeName#_OnSet_#MemberVarName#(intptr_t owner, const EVariant& value)
{
    #ENodeName#* nodeSubPtr = (#ENodeName#*)owner;
    nodeSubPtr->#MemberVarName# = #MemberVarTypeConverter#value.to_#MemberVarType#();
}
)";

    const char* strData3_3_protected = R"(
/**class set property functions*/
void #ENodeName#_OnSet_#MemberVarName#(intptr_t owner, const EVariant& value)
{
    #ENodeName#* nodeSubPtr = (#ENodeName#*)owner;
    nodeSubPtr->*_autogenGetMember(_Tag_#ENodeName#_#MemberVarName#{}) = #MemberVarTypeConverter#value.to_#MemberVarType#();
}
)";

    const char* strData3_ptr = R"(
/**class set property functions, for ENodePtr node pointer member (via EVariant::to_ENodePtr())*/
void #ENodeName#_OnSet_#MemberVarName#(intptr_t owner, const EVariant& value)
{
    #ENodeName#* nodeSubPtr = (#ENodeName#*)owner;
    #MEMBER_VAR_VALUE_ACCESS# = value.to_ENodePtr();
}
)";

    const char* strData3_variant = R"(
/**class set property functions, for EVariant generic value member (copy assign)*/
void #ENodeName#_OnSet_#MemberVarName#(intptr_t owner, const EVariant& value)
{
    #ENodeName#* nodeSubPtr = (#ENodeName#*)owner;
    #MEMBER_VAR_VALUE_ACCESS# = value;
}
)";

    const char* strData4 = R"(
/**class get property functions*/
void #ENodeName#_OnGet_#MemberVarName#(intptr_t owner, EVariant& value)
{
    #ENodeName#* nodeSubPtr = (#ENodeName#*)owner;
    nodeSubPtr->OnGet_#MemberVarName#(value.to_#MemberVarType#());
}
)";

    const char* strData4_4 = R"(
/**class get property functions*/
void #ENodeName#_OnGet_#MemberVarName#(intptr_t owner, EVariant& value)
{
    #ENodeName#* nodeSubPtr = (#ENodeName#*)owner;
    value = nodeSubPtr->#MemberVarName#;
}
)";

    const char* strData4_4_protected = R"(
/**class get property functions*/
void #ENodeName#_OnGet_#MemberVarName#(intptr_t owner, EVariant& value)
{
    #ENodeName#* nodeSubPtr = (#ENodeName#*)owner;
    value = nodeSubPtr->*_autogenGetMember(_Tag_#ENodeName#_#MemberVarName#{});
}
)";

    const char* strData4_ptr = R"(
/**class get property functions, for ENodePtr node pointer member (via EVariant::operator=(const ENodePtr&))*/
void #ENodeName#_OnGet_#MemberVarName#(intptr_t owner, EVariant& value)
{
    #ENodeName#* nodeSubPtr = (#ENodeName#*)owner;
    value = #MEMBER_VAR_VALUE_ACCESS#;
}
)";

    const char* strData5 = R"(
/**Merged construct function - creates/fills ENodeMeta*/
void #ENodeName#_construct_autogen(ENode* nodePtr)
{
    #ENodeName#* nodeSubPtr = (#ENodeName#*)nodePtr;
    ENodeMetaPtr metaPtr = nodePtr->getMeta();
    if (metaPtr == nullptr)
    {
        metaPtr = new ENodeMeta();
    }

    metaPtr->setClassName("#ENodeName#");
    metaPtr->setClassDescription("#ENodeDescription#");

    #LOOPSTA_MEMBER_FUN#
    /**add class member function to metaPtr: #MemberFunName#*/
    {
        ENodeMetaFunctionPtr fun = new #ENodeName#_MemberFun_#MemberFunName#();
        fun->setName("#MemberFunName#");
        fun->nameCN = "#MemberFunNameCN#";
        fun->setFunType(ENodeMetaFunction::FunType::CLASS_MEMBER);
        fun->setOwner((intptr_t)nodePtr);
        fun->setGroupName("#MemberFunGroupName#");
        fun->setIndex(#MemberFunIndex#);
        fun->description = "#MemberFunDescription#";
        fun->descriptionEN = "#MemberFunDescriptionEN#";

        {
            ENodeMetaPropertyPtr prop = new ENodeMetaProperty();
            prop->name = "returnValue";
            prop->typeName = "#MemberFunReturnType#";
            fun->setReturnProperty(prop);
        }

        #LOOPSTA#
        {
            ENodeMetaPropertyPtr prop = new ENodeMetaProperty();
            prop->name = "#parameterName#";
            prop->typeName = "#parameterType#";
            fun->addProperty(prop);
        }
        #LOOPEND#

        metaPtr->addFunction(fun);
    }
    #LOOPEND_MEMBER_FUN#

    /**add properties to metaPtr*/
    #LOOPSTA_MEMBER_VAR#
    /**property #MemberVarName#*/
    {
        ENodeMetaPropertyPtr prop = new ENodeMetaProperty();
        prop->name = "#MemberVarName#";
        prop->nameCN = "#MemberVarNameCN#";
        prop->typeName = "#PROP_TYPE_NAME#";
        prop->value = #MEMBER_VAR_VALUE_INIT#;
        prop->m_owner = (intptr_t)nodeSubPtr;
        prop->m_funSetProperty = #ENodeName#_OnSet_#MemberVarName#;
        prop->m_funGetProperty = #ENodeName#_OnGet_#MemberVarName#;
        prop->ifEnum = #PROP_IS_ENUM#;
        #FILL_ENUM_NAMES#
        prop->description = "#MemberVarDescription#";
        prop->descriptionEN = "#MemberVarDescriptionEN#";
        prop->ifReadOnly = #MEMBER_IF_READ_ONLY#;
        prop->groupName = "#MemberVarGroupName#";
        prop->index = #MemberVarIndex#;

        metaPtr->addProperty(prop);
    }
    #LOOPEND_MEMBER_VAR#

    nodePtr->setMeta(metaPtr);
}
)";

    const char* strData6 = R"(
)";



    const char* strData9 = R"(
#endif // #ENodeName#_H
    )";
    // const char* strData2 = "\
// [>*class member functions<]\n\
// class #ENodeName#_MemberFun_#MemberFunName# : public ENodeMetaFunction\n\
        // ";
    m_templateInclude = strData1;
    m_templateMemberFunction = strData2;
    m_templateMemberValueSetFun = strData3;
    m_templateMemberValueSetFun_default = strData3_3;
    m_templateMemberValueGetFun = strData4;
    m_templateMemberValueGetFun_default = strData4_4;
    m_templateMemberValueSetFun_default_protected = strData3_3_protected;
    m_templateMemberValueGetFun_default_protected = strData4_4_protected;
    m_templateMemberValueSetFun_ptr = strData3_ptr;
    m_templateMemberValueGetFun_ptr = strData4_ptr;
    m_templateMemberValueSetFun_variant = strData3_variant;
    m_templateAccessor = strData0_accessor;
    m_templateAccessorTag = strData0_tag;
    m_templateCreateMetaFunction = strData5;
    m_templateConstructFunction = strData6;
    m_templateEnd = strData9;
}

void AutogenCodeGenerator::classToFile_h(CppInfo::ClassPtr c, const EString& fileName)
{
    std::ofstream file(fileName.data());
    if (!file)
    {
        ELOG_ERROR("Failed to open file %s", fileName.data());
        return;
    }

    EString content;
    this->replaceTemplateInclude(this->m_templateInclude_h, c, content);
    this->replaceTemplateInclude(this->m_templateConstructFunction_h, c, content);
    this->replaceTemplateInclude(this->m_templateRegistPluginFunction_h, c, content);
    this->replaceTemplateInclude(this->m_templateEnd_h, c, content);

    file << content.data() << std::endl;

    file.close();
}

void AutogenCodeGenerator::fillTemplateStr_h()
{
    const char* strData1 = R"(
#ifndef #ENodeName#_H
#define #ENodeName#_H

#include <ECommonDefines.h>
#include <Node/ENode.h>
    )";

    const char* strData2 = R"(
/**Called by #ENodeName#'s construct function*/
void #ENodeName#_construct_autogen(ENode* nodePtr);
    )";
    const char* strData3 = R"(
void #ENodeName#_registToPlugin(const ENodePtr& rootType);
)";
    const char* strData4 = R"(
#endif // #ENodeName#_H
    )";

    m_templateInclude_h = strData1;
    m_templateConstructFunction_h = strData2;
    m_templateRegistPluginFunction_h = strData3;
    m_templateEnd_h = strData4;
}

void AutogenCodeGenerator::classToFilePluginRegist_hpp(CppInfo::ClassPtr c, const EString& fileName)
{
    std::ofstream file(fileName.data());
    if (!file)
    {
        ELOG_ERROR("Failed to open file %s", fileName.data());
        return;
    }

    EString content;
    this->replaceTemplateInclude(this->m_templateInclude_h_plugin, c, content);
    this->replaceTemplateFactoryFunction(this->m_templateFactoryFunction_plugin, c, content);
    this->replaceTemplateRegistPluginFunction(this->m_templateRegistPluginFunction_plugin, c, content);

    file << content.data() << std::endl;

    file.close();
}

void AutogenCodeGenerator::fillTemplateStr_plugin()
{
    const char* strData1 = R"(
#include <ECommonDefines.h>
#include <Node/ENode.h>
#include <#ENodeName#.h>
    )";

    const char* strData7 = R"(

/**class factory functions*/
class #ENodeName#_factoryFun : public ENodeMetaFunction
{
    virtual void callInternal(intptr_t nodePtr, ... )
    {
        va_list args;
        va_start(args, nodePtr);
        EVariant* valueReturn = va_arg(args, EVariant*);

        #ENodeName#* newPtr = new #ENodeName#();
        *valueReturn = (intptr_t)newPtr;

        va_end(args);
    }
};
    )";

    // ⚠️ 改本模板(以及本文件里任何生成模板)之后, **必须**删掉各插件的增量标记
    //    `build/<Plugin>/ExeReflection_fileInfo.txt`, 否则 ExeReflection 会因为
    //    Nodes/*.h 的 mtime 没变而**整体跳过重新生成** —— 生成器改了、产物没变,
    //    而且是静默的(编译照样过)。标记里只记了 .h 的 mtime, 不记生成器自身的版本。
    const char* strData8 = R"(
void #ENodeName#_registToPlugin(const ENodePtr& rootType)
{
    ENodePtr type(new ENode);
    type->setName("#ENodeName#");
    type->setDescription("#ENodeDescription#");

    //类名: 与 setName 同值。这样"类型名"在本节点上**只有一个来源**
    // —— ENodeMeta::getClassName() 在**实例**(见上面的 _construct_autogen)与**类型树节点**
    //   上返回一致的值; 少了这一句, 类型节点的 getClassName() 拿到的是 new ENode() 的 "ENode",
    //   于是 is-a / 按类名查找这类用法会**静默判否**(踩过两次: DialogTypeList 的 is-a,
    //   以及 PluginLua 的 ELuaTypeRegistrar —— 它的 `typeName != "ENode"` 守卫实际跳过了全部类型)。
    type->getOrCreatMeta()->setClassName("#ENodeName#");

    ENodeMetaFunctionPtr fun = new #ENodeName#_factoryFun();

    fun->setName("#ENodeName#_Fun_factory");
    fun->setFunType(ENodeMetaFunction::FunType::CONSTRUCTOR);

    type->getOrCreatMeta()->addFunction(fun);

    //父类链(完整祖先名列表; 供 Node 引用选择器做 is-a 类型过滤, 见 EManager::isTypeOf)
    type->getOrCreatMeta()->setParentClassNames(#ENodeParentNames#);

    rootType->addChild(type);
}

// ENodeMetaFunctionPtr #ENodeName#Autogen_getFactoryFun()
// {
    // ENodeMetaFunctionPtr fun = new ENodeTestAutogen_Fun_factory();

    // fun->setName("ENodeTestAutogen_Fun_factory");
    // fun->setFunType(ENodeMetaFunction::FunType::CONSTRUCTOR);


    // return fun;
// }
    )";

    m_templateInclude_h_plugin = strData1;
    m_templateFactoryFunction_plugin = strData7;
    m_templateRegistPluginFunction_plugin = strData8;
}
