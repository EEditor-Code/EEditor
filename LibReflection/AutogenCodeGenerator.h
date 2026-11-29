#ifndef AUTOGENCODEGENERATOR_H
#define AUTOGENCODEGENERATOR_H

#include <DefineLibReflection.h>
#include <ECommonDefines.h>
#include <CppInfo.h>

#include <vector>

//This is the new version of reflection code generation
class AutogenCodeGenerator;
typedef ESmartPtr<AutogenCodeGenerator> AutogenCodeGeneratorPtr;
class REFLECTION_DLL AutogenCodeGenerator : public Referenced
{
public:
    AutogenCodeGenerator();
    ~AutogenCodeGenerator();

    /**The output data of wrap code generation*/
    std::vector<CppInfo::ClassPtr> m_wrapClassList;

    /**write to file, this is the entry function of this class*/
    void collectionToFiles(CppInfo::CppCollectionPtr collPtr, const EString& dirName);

    /**Check if a type name is supported by EVariant for code generation*/
    static bool isEVariantSupportedType(const EString& typeName);

    /**Check if a type name is an enum declared in the class (enum list of the class)*/
    static bool isEnumTypeOfClass(const EString& typeName, const CppInfo::ClassPtr& c);

    /**Check if a type name is a smart pointer type like EItemPtr (starts with "E", ends with "Ptr")*/
    static bool isEPtrType(const EString& typeName);

    /**write a Class to a h file*/

    virtual CppInfo::ClassPtr classToWrapClass(CppInfo::ClassPtr oldC  );

    void copyParentClassToClass(CppInfo::ClassPtr parent, CppInfo::ClassPtr c);

protected:
    void classToFile_cpp(CppInfo::ClassPtr c, const EString& fileName);

    void addWrapClassPrintInfoStr(CppInfo::ClassPtr c, EString& content);
    void replaceTemplateInclude(const EString& templateStr, CppInfo::ClassPtr c, EString& content);
    void replaceTemplateMemberFun(const EString& templateStr, CppInfo::ClassPtr c, CppInfo::FunctionPtr fun, EString& content);
    void replaceTemplateMemberVar(const EString& templateStr, CppInfo::ClassPtr c, CppInfo::VariablePtr var, EString& content);
    void replaceMemberVarBlock(CppInfo::ClassPtr c, CppInfo::VariablePtr var, EString& content);
    void replaceTemplateCreateMetaFunction(const EString& templateStr, CppInfo::ClassPtr c, EString& content);
    void replaceTemplateConstructFunction(const EString& templateStr, CppInfo::ClassPtr c, EString& content);
    void replaceTemplateFactoryFunction(const EString& templateStr, CppInfo::ClassPtr c, EString& content);
    void replaceTemplateRegistPluginFunction(const EString& templateStr, CppInfo::ClassPtr c, EString& content);
    void replaceTemplateEnd(const EString& templateStr, CppInfo::ClassPtr c, EString& content);

    /*Fill m_templateStr for code generation, be called in construct function*/
    void fillTemplateStr_cpp();
    EString m_templateInclude;
    EString m_templateMemberFunction;
    EString m_templateMemberValueSetFun;
    EString m_templateMemberValueSetFun_default;
    EString m_templateMemberValueGetFun;
    EString m_templateMemberValueGetFun_default;
    EString m_templateMemberValueSetFun_default_protected;
    EString m_templateMemberValueGetFun_default_protected;
    EString m_templateMemberValueSetFun_ptr;
    EString m_templateMemberValueGetFun_ptr;
    EString m_templateAccessor;
    EString m_templateAccessorTag;
    EString m_templateCreateMetaFunction;
    EString m_templateConstructFunction;
    EString m_templateEnd;

    void classToFile_h(CppInfo::ClassPtr c, const EString& fileName);
    void fillTemplateStr_h();
    EString m_templateInclude_h;
    EString m_templateConstructFunction_h;
    EString m_templateRegistPluginFunction_h;
    EString m_templateEnd_h;

    void classToFilePluginRegist_hpp(CppInfo::ClassPtr c, const EString& fileName);
    void fillTemplateStr_plugin();
    EString m_templateInclude_h_plugin;
    EString m_templateFactoryFunction_plugin;
    EString m_templateRegistPluginFunction_plugin;

};

#endif // AUTOGENCODEGENERATOR_H
