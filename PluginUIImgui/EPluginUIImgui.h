#ifndef H_EPluginUIImgui
#define H_EPluginUIImgui

#include <ECommonDefines.h>
#include <Document/EDocument.h>
#include <Plugin/EPlugin.h>
#include <Timer/ETimer.h>

#include "DefinePluginUIImgui.h"
#include "Items/EUILogImgui.h"
#include "Items/EUIMainWindowImgui.h"
#include "Items/EUIMenuImgui.h"
#include "Items/EUIPropertyImgui.h"
#include "Items/EUITreeImgui.h"
#include "Items/EUIVisitorTick.h"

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
    void onTimerTimeout();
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
    ETimer m_timer;
    int m_newDocumentRegId = -1;
    int m_switchDocumentRegId = -1;
    int m_closeDocumentRegId = -1;
};

/**Interface of PluginUIImgui*/
extern "C" DLL_PluginUIImgui EPluginPtr EPluginExportFunction();

#endif // H_EPluginUIImgui
