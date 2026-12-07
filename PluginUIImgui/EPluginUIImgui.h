#ifndef H_EPluginUIImgui
#define H_EPluginUIImgui

#include <ECommonDefines.h>
#include <Plugin/EPlugin.h>
#include <Timer/ETimer.h>

#include "DefinePluginUIImgui.h"
#include "Items/EUIMainWindowImgui.h"
#include "Items/EUIVisitorTick.h"

class EPluginUIImgui;
typedef ESmartPtr<EPluginUIImgui> EPluginUIImguiPtr;

/** ImGui UI 插件：在插件内部创建窗口、D3D11 设备和 ImGui 主循环。 */
class DLL_PluginUIImgui EPluginUIImgui : public EPlugin
{
public:
    EPluginUIImgui();
    virtual ~EPluginUIImgui();

    virtual EString getName();
    virtual EString getDescription();
    virtual void registThis();
    virtual void initThis();

private:
    void onTimerTimeout();

    EUIMainWindowImguiPtr m_mainWindow;
    EUIVisitorTickPtr m_visitorTick;
    ETimer m_timer;
};

/**Interface of PluginUIImgui*/
extern "C" DLL_PluginUIImgui EPluginPtr EPluginExportFunction();

#endif // H_EPluginUIImgui
