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
        "intptr_t",
        "EIntList",
        "EDoubleList",
        "EStringList",
        "EBoolList",
        // 文件引用(EVariant::FILE_INFO)。虽是 E…Ptr 形式, 但已注册为独立 EVariant 类型,
        // 走 EVariant 正常路径(见下方 ifPtrType 的"白名单优先"注释)
        "EFileInfoPtr",
        // 泛型值: 面板侧有 WidgetVariantEVariant(类型下拉+动态子编辑器);
        // EVariant 提供 to_EVariant()/赋值, 生成模板按 value.to_EVariant() 自动拼接
        "EVariant"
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

bool AutogenCodeGenerator::isEPtrType(const EString& typeName)
{
    // E 开头、Ptr 结尾的智能指针类型(如 EItemPtr、ESensorPtr),
    // 生成代码中按 EVariant 的 intptr_t 处理
    return EStringUtil::left(typeName, 1) == "E"
            && EStringUtil::right(typeName, 3) == "Ptr";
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
                //When a parent EItem class is also compiled with autgen code,
                //then child EItem class is constructed and parent is constructed implict.
                //And it is the same EItemMetae for child and parent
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
        if(EStringUtil::left(var->name, 3) == "ui_"
            )
        {
            //ui_ 变量规则:非 private;类型受 EVariant 支持(白名单或本类枚举),
            //或为 E...Ptr 智能指针(生成代码中按 intptr_t 处理),否则跳过并告警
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
            if (AutogenCodeGenerator::isEPtrType(var->typeName))
            {
                newC->variableList.push_back(var);
                continue;
            }
            ELOG_ERROR("ui_ variable \"%s\" (%s) skipped: type not supported by EVariant",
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
    // 使生成的代码中函数与变量的排列顺序与 EItem 头文件保持一致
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

    //按头文件声明顺序(index)归并遍历函数与变量,使生成代码中成员排列顺序与 EItem 头文件一致
    //loop member functions for "EItemInPlugin_MemberFun_ui_testAdd"
    //loop member var for "EItemInPlugin_OnSet_ui_testDouble"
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
    temp = EStringUtil::replace(temp, "#EItemName#", c->name.data());
    content += temp;
}

void AutogenCodeGenerator::replaceTemplateMemberFun(const EString& templateStr, CppInfo::ClassPtr c, CppInfo::FunctionPtr fun, EString& content)
{
    EString temp = templateStr;

        //replace class name and function name
        temp = EStringUtil::replace(temp, "#EItemName#", c->name.data());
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
    temp = EStringUtil::replace(temp, "#EItemName#", c->name.data());
    temp = EStringUtil::replace(temp, "#MemberVarName#", var->name.data());
    temp = EStringUtil::replace(temp, "#MemberVarGroupName#", var->userData.data());
    temp = EStringUtil::replace(temp, "#MemberVarDescription#", escapeCppLiteral(var->description));
    temp = EStringUtil::replace(temp, "#MemberVarDescriptionEN#", escapeCppLiteral(var->descriptionEN));
    temp = EStringUtil::replace(temp, "#MemberVarNameCN#", escapeCppLiteral(var->nameCN));
    temp = EStringUtil::replace(temp, "#MEMBER_IF_READ_ONLY#", var->ifReadOnly ? "true" : "false");
    temp = EStringUtil::replace(temp, "#MemberVarIndex#", std::to_string(var->index).data());

    // 成员访问表达式(非 protected:itemSubPtr->ui_xxx;protected:accessor 表达式)
    EString accessExpr;
    if (var->accessLevel == CppInfo::AccessProtected)
    {
        accessExpr = "itemSubPtr->*_autogenGetMember(_Tag_";
        accessExpr += c->name;
        accessExpr += "_";
        accessExpr += var->name;
        accessExpr += "{})";
    }
    else
    {
        accessExpr = "itemSubPtr->";
        accessExpr += var->name;
    }
    temp = EStringUtil::replace(temp, "#MEMBER_VAR_VALUE_ACCESS#", accessExpr.data());

    // E...Ptr 智能指针按 intptr_t 处理:typeName 用 intptr_t,value 初始化存指针地址
    //
    // ★ 白名单优先: 像 EFileInfoPtr 这样"既是 E…Ptr 形式、又已注册为独立 EVariant 类型"的,
    //   必须走 EVariant 正常路径 —— 否则这里会生成 value.to_intptr_t() 并置 ifItemRef=true,
    //   面板就会给出 EItem 引用选择器(而不是文件控件), 与 EVariant 里存的实际类型也对不上。
    //   (成员变量的取舍在收集阶段已经按同一优先级判过: 先查白名单, 再查 isEPtrType)
    bool ifPtrType = AutogenCodeGenerator::isEPtrType(var->typeName)
                     && !AutogenCodeGenerator::isEVariantSupportedType(var->typeName);
    EString memberVarType = ifPtrType ? EString("intptr_t") : var->typeName;
    EString initExpr = ifPtrType
            ? EString("(intptr_t)((") + accessExpr + ").get())"
            : accessExpr;
    temp = EStringUtil::replace(temp, "#MEMBER_VAR_VALUE_INIT#", initExpr.data());
    // accessor tag 的成员指针类型必须用真实类型(如 EItemPtr),不能是 intptr_t
    temp = EStringUtil::replace(temp, "#MemberVarRealType#", var->typeName.data());
    // E...Ptr 成员标记为 Item 引用(面板据此提供 Item 引用选择器);
    // 普通 intptr_t(如 m_attached 指向 Qt 树节点)保持 false, 面板仍按内嵌控件显示
    temp = EStringUtil::replace(temp, "#PROP_IF_ITEM_REF#", ifPtrType ? "true" : "false");
    // E...Ptr 成员的可引用类型名(声明类型去 "Ptr" 后缀, 如 E3DPointCloudPtr→E3DPointCloud);
    // 供引用选择器按 is-a 过滤候选(EManager::isTypeOf); 非引用属性为空串
    EString refClassName;
    if (ifPtrType && var->typeName.size() > 3)
    {
        refClassName = var->typeName.substr(0, var->typeName.size() - 3);
    }
    temp = EStringUtil::replace(temp, "#PROP_REF_CLASS_NAME#", refClassName.data());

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
    //#EItemName#_OnSet_#MemberVarName#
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

    //#EItemName#_OnGet_#MemberVarName#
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
    //loop member var for "EItemInPlugin_OnSet_ui_testDouble"

    // E...Ptr 智能指针变量:不调用用户 OnSet_/OnGet_ 回调(参数类型无法从模板确定),
    // 直接生成指针专用 OnSet/OnGet(按 intptr_t 存取);protected 仍先生成 accessor tag
    //
    // ★ 白名单优先(与收集阶段 :190 / 生成阶段 :480 同一优先级):
    //   EFileInfoPtr 这类"既是 E…Ptr 形式、又已注册为独立 EVariant 类型"的**不能**进这里 ——
    //   本分支会 return, 生成 value.to_intptr_t() 的指针专用 OnSet/OnGet, 与 EVariant 里
    //   实际存的 FILE_INFO 对不上。(漏了这处守卫时, 前两处改了也白改: autogen 照旧生成 Ptr 版)
    if (AutogenCodeGenerator::isEPtrType(var->typeName)
        && !AutogenCodeGenerator::isEVariantSupportedType(var->typeName))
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
    temp = EStringUtil::replace(temp, "#EItemName#", c->name.data());
    temp = EStringUtil::replace(temp, "#EItemDescription#", escapeCppLiteral(c->description));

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
    temp = EStringUtil::replace(temp, "#EItemName#", c->name.data());
    content += temp;
}

void AutogenCodeGenerator::replaceTemplateFactoryFunction(const EString& templateStr, CppInfo::ClassPtr c, EString& content)
{
    EString temp = templateStr;
    temp = EStringUtil::replace(temp, "#EItemName#", c->name.data());
    content += temp;
}

void AutogenCodeGenerator::replaceTemplateRegistPluginFunction(const EString& templateStr, CppInfo::ClassPtr c, EString& content)
{
    EString temp = templateStr;
    temp = EStringUtil::replace(temp, "#EItemName#", c->name.data());
    temp = EStringUtil::replace(temp, "#EItemDescription#", escapeCppLiteral(c->description));
    // 父类链: clang 解析的完整祖先名列表(如 E3DNode,E3DPointCloud,EItem,Referenced),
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
    temp = EStringUtil::replace(temp, "#EItemParentNames#", parentNames.data());
    content += temp;
}

void AutogenCodeGenerator::replaceTemplateEnd(const EString& templateStr, CppInfo::ClassPtr c, EString& content)
{
    EString temp = templateStr;
    temp = EStringUtil::replace(temp, "#EItemName#", c->name.data());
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
struct _Tag_#EItemName#_#MemberVarName# { using type = #MemberVarRealType# #EItemName#::*; };
#MemberVarRealType# #EItemName#::* _autogenGetMember(_Tag_#EItemName#_#MemberVarName#);
template struct _AutogenAccessor<_Tag_#EItemName#_#MemberVarName#, &#EItemName#::#MemberVarName#>;
)";

    const char* strData1 = R"(
#include <ECommonDefines.h>
#include <Item/EItem.h>
#include <Item/EItemMeta.h>
#include <type_traits>
#include <utility>
//#include <#EItemName#.h>
//#include <Autogen/#EItemName#_autogen.h>
    )";

    // const char* strData2 = "\
// class #EItemName#_MemberFun_#MemberFunName# : public EItemMetaFunction\
// {\
// virtual void callInternal(intptr_t itemPtr, ... )\
// ";

// {\n\
// va_list args;\n\

             // va_start(args, itemPtr);\n\


             // EVariant* valueReturn = va_arg(args, EVariant*);
// #LOOPSTA#    EVariant* value_#parameterName# = va_arg(args, EVariant*);
// #LOOPEND#

             // #EItemName#* itemSubPtr = (#EItemName#*)this->getOwner();
                 // itemSubPtr->#MemberFunName#(
// #LOOPSTA#                  value_#parameterName#->to_#parameterType#(),#LOOPEND#
                      // );

             // va_end(args);
         // }
// };

    const char* strData2 = R"(
/**class member functions*/
class #EItemName#_MemberFun_#MemberFunName# : public EItemMetaFunction
{
         virtual void callInternal(intptr_t itemPtr, ... )
         {
             va_list args;
             va_start(args, itemPtr);

             EVariant* valueReturn = va_arg(args, EVariant*);
            #LOOPSTA#    
            EVariant* value_#parameterName# = va_arg(args, EVariant*);
            #LOOPEND#

             #EItemName#* itemSubPtr = (#EItemName#*)this->getOwner();
             #MemberFunReturnAssign#itemSubPtr->#MemberFunName#(
                    #LOOPSTA#                  
                        value_#parameterName#->to_#parameterType#(),#LOOPEND#
                      );

             va_end(args);
         }
};
    )";

    const char* strData3 = R"(
/**class set property functions*/
void #EItemName#_OnSet_#MemberVarName#(intptr_t owner, const EVariant& value)
{
    #EItemName#* itemSubPtr = (#EItemName#*)owner;
    itemSubPtr->#MemberVarName# = #MemberVarTypeConverter#value.to_#MemberVarType#();
    itemSubPtr->OnSet_#MemberVarName#(#MemberVarTypeConverter#value.to_#MemberVarType#());
}
)";

    const char* strData3_3 = R"(
/**class set property functions*/
void #EItemName#_OnSet_#MemberVarName#(intptr_t owner, const EVariant& value)
{
    #EItemName#* itemSubPtr = (#EItemName#*)owner;
    itemSubPtr->#MemberVarName# = #MemberVarTypeConverter#value.to_#MemberVarType#();
}
)";

    const char* strData3_3_protected = R"(
/**class set property functions*/
void #EItemName#_OnSet_#MemberVarName#(intptr_t owner, const EVariant& value)
{
    #EItemName#* itemSubPtr = (#EItemName#*)owner;
    itemSubPtr->*_autogenGetMember(_Tag_#EItemName#_#MemberVarName#{}) = #MemberVarTypeConverter#value.to_#MemberVarType#();
}
)";

    const char* strData3_ptr = R"(
/**class set property functions, for E...Ptr smart pointer member (stored as intptr_t in EVariant)*/
void #EItemName#_OnSet_#MemberVarName#(intptr_t owner, const EVariant& value)
{
    #EItemName#* itemSubPtr = (#EItemName#*)owner;
    // 注:->* 解引用表达式在 decltype 中推导为引用类型,需 remove_reference
    using PtrT = typename std::remove_reference<decltype(#MEMBER_VAR_VALUE_ACCESS#)>::type;
    using RawT = typename std::remove_reference<decltype(*std::declval<PtrT>())>::type;
    #MEMBER_VAR_VALUE_ACCESS# = PtrT((RawT*)value.to_intptr_t());
}
)";

    const char* strData4 = R"(
/**class get property functions*/
void #EItemName#_OnGet_#MemberVarName#(intptr_t owner, EVariant& value)
{
    #EItemName#* itemSubPtr = (#EItemName#*)owner;
    itemSubPtr->OnGet_#MemberVarName#(value.to_#MemberVarType#());
}
)";

    const char* strData4_4 = R"(
/**class get property functions*/
void #EItemName#_OnGet_#MemberVarName#(intptr_t owner, EVariant& value)
{
    #EItemName#* itemSubPtr = (#EItemName#*)owner;
    value = itemSubPtr->#MemberVarName#;
}
)";

    const char* strData4_4_protected = R"(
/**class get property functions*/
void #EItemName#_OnGet_#MemberVarName#(intptr_t owner, EVariant& value)
{
    #EItemName#* itemSubPtr = (#EItemName#*)owner;
    value = itemSubPtr->*_autogenGetMember(_Tag_#EItemName#_#MemberVarName#{});
}
)";

    const char* strData4_ptr = R"(
/**class get property functions, for E...Ptr smart pointer member (stored as intptr_t in EVariant)*/
void #EItemName#_OnGet_#MemberVarName#(intptr_t owner, EVariant& value)
{
    #EItemName#* itemSubPtr = (#EItemName#*)owner;
    value = (intptr_t)((#MEMBER_VAR_VALUE_ACCESS#).get());
}
)";

    const char* strData5 = R"(
/**Merged construct function - creates/fills EItemMeta*/
void #EItemName#_construct_autogen(EItem* itemPtr)
{
    #EItemName#* itemSubPtr = (#EItemName#*)itemPtr;
    EItemMetaPtr metaPtr = itemPtr->getMeta();
    if (metaPtr == nullptr)
    {
        metaPtr = new EItemMeta();
    }

    metaPtr->setClassName("#EItemName#");
    metaPtr->setClassDescription("#EItemDescription#");

    #LOOPSTA_MEMBER_FUN#
    /**add class member function to metaPtr: #MemberFunName#*/
    {
        EItemMetaFunctionPtr fun = new #EItemName#_MemberFun_#MemberFunName#();
        fun->setName("#MemberFunName#");
        fun->nameCN = "#MemberFunNameCN#";
        fun->setFunType(EItemMetaFunction::FunType::CLASS_MEMBER);
        fun->setOwner((intptr_t)itemPtr);
        fun->setGroupName("#MemberFunGroupName#");
        fun->setIndex(#MemberFunIndex#);
        fun->description = "#MemberFunDescription#";
        fun->descriptionEN = "#MemberFunDescriptionEN#";

        {
            EItemMetaPropertyPtr prop = new EItemMetaProperty();
            prop->name = "returnValue";
            prop->typeName = "#MemberFunReturnType#";
            fun->setReturnProperty(prop);
        }

        #LOOPSTA#
        {
            EItemMetaPropertyPtr prop = new EItemMetaProperty();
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
        EItemMetaPropertyPtr prop = new EItemMetaProperty();
        prop->name = "#MemberVarName#";
        prop->nameCN = "#MemberVarNameCN#";
        prop->typeName = "#MemberVarType#";
        prop->value = #MEMBER_VAR_VALUE_INIT#;
        prop->m_owner = (intptr_t)itemSubPtr;
        prop->m_funSetProperty = #EItemName#_OnSet_#MemberVarName#;
        prop->m_funGetProperty = #EItemName#_OnGet_#MemberVarName#;
        prop->ifEnum = #PROP_IS_ENUM#;
        #FILL_ENUM_NAMES#
        prop->description = "#MemberVarDescription#";
        prop->descriptionEN = "#MemberVarDescriptionEN#";
        prop->ifReadOnly = #MEMBER_IF_READ_ONLY#;
        prop->ifItemRef = #PROP_IF_ITEM_REF#;
        prop->refClassName = "#PROP_REF_CLASS_NAME#";
        prop->groupName = "#MemberVarGroupName#";
        prop->index = #MemberVarIndex#;

        metaPtr->addProperty(prop);
    }
    #LOOPEND_MEMBER_VAR#

    itemPtr->setMeta(metaPtr);
}
)";

    const char* strData6 = R"(
)";



    const char* strData9 = R"(
#endif // #EItemName#_H
    )";
    // const char* strData2 = "\
// [>*class member functions<]\n\
// class #EItemName#_MemberFun_#MemberFunName# : public EItemMetaFunction\n\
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
#ifndef #EItemName#_H
#define #EItemName#_H

#include <ECommonDefines.h>
#include <Item/EItem.h>
    )";

    const char* strData2 = R"(
/**Called by #EItemName#'s construct function*/
void #EItemName#_construct_autogen(EItem* itemPtr);
    )";
    const char* strData3 = R"(
void #EItemName#_registToPlugin(const EItemPtr& rootType);
)";
    const char* strData4 = R"(
#endif // #EItemName#_H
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
#include <Item/EItem.h>
#include <#EItemName#.h>
    )";

    const char* strData7 = R"(

/**class factory functions*/
class #EItemName#_factoryFun : public EItemMetaFunction
{
    virtual void callInternal(intptr_t itemPtr, ... )
    {
        va_list args;
        va_start(args, itemPtr);
        EVariant* valueReturn = va_arg(args, EVariant*);

        #EItemName#* newPtr = new #EItemName#();
        *valueReturn = (intptr_t)newPtr;

        va_end(args);
    }
};
    )";

    // ⚠️ 改本模板(以及本文件里任何生成模板)之后, **必须**删掉各插件的增量标记
    //    `build/<Plugin>/ExeReflection_fileInfo.txt`, 否则 ExeReflection 会因为
    //    Items/*.h 的 mtime 没变而**整体跳过重新生成** —— 生成器改了、产物没变,
    //    而且是静默的(编译照样过)。标记里只记了 .h 的 mtime, 不记生成器自身的版本。
    const char* strData8 = R"(
void #EItemName#_registToPlugin(const EItemPtr& rootType)
{
    EItemPtr type(new EItem);
    type->setName("#EItemName#");
    type->setDescription("#EItemDescription#");

    //类名: 与 setName 同值。这样"类型名"在本节点上**只有一个来源**
    // —— EItemMeta::getClassName() 在**实例**(见上面的 _construct_autogen)与**类型树节点**
    //   上返回一致的值; 少了这一句, 类型节点的 getClassName() 拿到的是 new EItem() 的 "EItem",
    //   于是 is-a / 按类名查找这类用法会**静默判否**(踩过两次: DialogTypeList 的 is-a,
    //   以及 PluginLua 的 ELuaTypeRegistrar —— 它的 `typeName != "EItem"` 守卫实际跳过了全部类型)。
    type->getOrCreatMeta()->setClassName("#EItemName#");

    EItemMetaFunctionPtr fun = new #EItemName#_factoryFun();

    fun->setName("#EItemName#_Fun_factory");
    fun->setFunType(EItemMetaFunction::FunType::CONSTRUCTOR);

    type->getOrCreatMeta()->addFunction(fun);

    //父类链(完整祖先名列表; 供 Item 引用选择器做 is-a 类型过滤, 见 EManager::isTypeOf)
    type->getOrCreatMeta()->setParentClassNames(#EItemParentNames#);

    rootType->addChild(type);
}

// EItemMetaFunctionPtr #EItemName#Autogen_getFactoryFun()
// {
    // EItemMetaFunctionPtr fun = new EItemTestAutogen_Fun_factory();

    // fun->setName("EItemTestAutogen_Fun_factory");
    // fun->setFunType(EItemMetaFunction::FunType::CONSTRUCTOR);


    // return fun;
// }
    )";

    m_templateInclude_h_plugin = strData1;
    m_templateFactoryFunction_plugin = strData7;
    m_templateRegistPluginFunction_plugin = strData8;
}
