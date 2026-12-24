#ifndef H_EPluginTemplate
#define H_EPluginTemplate

#include <Plugin/EPlugin.h>
#include <ECommonDefines.h>
#include "DefinePluginTemplate.h"


class EPluginTemplate;
typedef ESmartPtr<EPluginTemplate> EPluginTemplatePtr;
class DLL_PluginTemplate EPluginTemplate : public EPlugin
{
public:
    EPluginTemplate();
    virtual ~EPluginTemplate();

    virtual EString getName();
    virtual EString getDescription();
    virtual EString getMarkdownDocument();
    virtual void registThis();
    /**UI 建好并订阅模型之后插入根容器(见 createRootIfAbsent 的说明)*/
    virtual void afterInitThis();

protected:

};

/**Interface of PluginTemplate
 * */
extern "C" DLL_PluginTemplate EPluginPtr EPluginExportFunction();

#endif //H_EPluginTemplate 
