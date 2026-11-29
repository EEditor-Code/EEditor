#ifndef CPP_INFO_H
#define CPP_INFO_H

#include <DefineLibReflection.h>
#include <ECommonDefines.h>

#include <map>
#include <memory>
#include <vector>

namespace CppInfo
{
//
enum AccessLevel
{
    AccessPublic,
    AccessProtected,
    AccessPrivate
};

struct Variable;
typedef ESmartPtr<Variable> VariablePtr;
struct REFLECTION_DLL Variable : public Referenced
{
    EString name;
    EString typeName;//
    EString userData;
    EString description;///< 中文说明(\brief 段)
    EString descriptionEN;///< 英文说明(\~english 段; 旧格式无英文段时为空)
    EString nameCN;///< 中文显示名(\nameCN 段; 空 = 显示回退 i18n 表/代码名)
    AccessLevel accessLevel = AccessPrivate;
    bool ifReadOnly = false;
    int index = 0;///< 在头文件中声明的顺序,由 ClangFunction 解析时赋值
    EString getStrForDebug();
};

struct Function;
typedef ESmartPtr<Function> FunctionPtr;
struct REFLECTION_DLL Function : public Referenced
{
    EString userData;
    EString name;
    EString returnType;
    EString description;///< 中文说明(\brief 段; 与 Variable 同规则)
    EString descriptionEN;///< 英文说明(\~english 段)
    EString nameCN;///< 中文显示名(\nameCN 段)
    std::vector<VariablePtr> parameterList;

    bool ifPureVirtual = false;
    int index = 0;///< 在头文件中声明的顺序,由 ClangFunction 解析时赋值
    EString getStrForDebug();
};



struct Enum;
typedef ESmartPtr<Enum> EnumPtr;
struct REFLECTION_DLL Enum : public Referenced
{
    EString name;
    EStringList typeList;
    std::vector<int> valueList;

    EString getStrForDebug();
};

struct Class;
typedef ESmartPtr<Class> ClassPtr;
struct REFLECTION_DLL Class : public Referenced
{
    EString name;
    EString description;
    EStringList parentNameList;

    std::vector<FunctionPtr> constructorList;
    std::vector<FunctionPtr> destructorList;

    std::vector<VariablePtr> variableList;
    std::vector<FunctionPtr> functionList;
    std::vector<EnumPtr> enumList;

    bool ifPureVirtual = false;
    std::map<EString, EString> userData;

    void copyFrom(ClassPtr c);
    EString getStrForDebug();
};

struct CppCollection;
typedef ESmartPtr<CppCollection> CppCollectionPtr;
struct REFLECTION_DLL CppCollection : public Referenced
{
public:
    std::map<EString, ClassPtr> mapClassPtr;
    std::vector<ClassPtr> listClassPtr;

    EStringList needClassNameList;
    // EString focusedClassName;
    // QList<FunctionPtr> functionList;

    std::vector<EnumPtr> listEnumPtr;
    EString getStrForDebug();
};

struct CppFile;
typedef ESmartPtr<CppFile> CppFilePtr;
struct REFLECTION_DLL CppFile : public Referenced
{
public:
    EString fileName;
    EStringList incFilePathList;
    EStringList classNameList;
    EString getStrForDebug();
};

}

#endif // CPP_INFO_H
