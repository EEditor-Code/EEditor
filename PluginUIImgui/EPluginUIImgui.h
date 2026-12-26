#ifndef H_EPluginUIImgui
#define H_EPluginUIImgui

#include <ECommonDefines.h>
#include <Document/EDocument.h>
#include <Plugin/EPlugin.h>

#include "DefinePluginUIImgui.h"
#include "Nodes/EUILogImgui.h"
#include "Nodes/EUIMainWindowImgui.h"
#include "Nodes/EUIMenuImgui.h"
#include "Nodes/EUIPropertyImgui.h"
#include "Nodes/EUITreeImgui.h"
#include "Nodes/EUIVisitorTick.h"

class EPluginUIImgui;
typedef ESmartPtr<EPluginUIImgui> EPluginUIImguiPtr;

/** ImGui UI 插件：Windows 端用 vsg + vsgImGui 宿主窗口，Web 端用 WebGL2 + OpenGL3 宿主。 */
class DLL_PluginUIImgui EPluginUIImgui : public EPlugin
{
public:
    EPluginUIImgui();
    virtual ~EPluginUIImgui();

    virtual EString getName();
    virtual EString getDescription();
    virtual EString getMarkdownDocument();
    virtual void registThis();
    virtual void initThis();

private:
    /**主线程轮询委托: 按需渲染调度入口(由 EMainThreadPolling 每轮主循环调用)。*/
    void onPollingTick();
    void onNewDocument(const EDocumentPtr& document);
    void onSwitchDocument(const EDocumentPtr& document);
    void onCloseDocument(const EDocumentPtr& document);
    void onMenuVisibilityChanged();
    void onMenuResetLayout();

    EUIMainWindowImguiPtr m_mainWindow;
    EUITreeImguiPtr m_tree;
    EUIPropertyImguiPtr m_property;
    EUILogImguiPtr m_log;
    EUIMenuImguiPtr m_menu;
    EUIVisitorTickPtr m_visitorTick;
    int m_pollingRegId = -1;
    int m_newDocumentRegId = -1;
    int m_switchDocumentRegId = -1;
    int m_closeDocumentRegId = -1;
};

/**Interface of PluginUIImgui*/
extern "C" DLL_PluginUIImgui EPluginPtr EPluginExportFunction();

#endif // H_EPluginUIImgui
