#ifndef H_EPluginUIImgui
#define H_EPluginUIImgui

#include <ECommonDefines.h>
#include <Document/EDocument.h>
#include <Plugin/EPlugin.h>
#include <Timer/ETimer.h>

#include "DefinePluginUIImgui.h"
#include "Items/EUICentreImgui.h"
#include "Items/EUIMainWindowImgui.h"
#include "Items/EUIPropertyImgui.h"
#include "Items/EUITreeImgui.h"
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
    void onNewDocument(const EDocumentPtr& document);

    EUIMainWindowImguiPtr m_mainWindow;
    EUITreeImguiPtr m_tree;
    EUIPropertyImguiPtr m_property;
    EUICentreImguiPtr m_centre;
    EUIVisitorTickPtr m_visitorTick;
    ETimer m_timer;
    int m_newDocumentRegId = -1;
};

/**Interface of PluginUIImgui*/
extern "C" DLL_PluginUIImgui EPluginPtr EPluginExportFunction();

#endif // H_EPluginUIImgui
