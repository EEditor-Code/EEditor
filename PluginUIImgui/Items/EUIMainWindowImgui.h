#ifndef H_EUIMainWindowImgui
#define H_EUIMainWindowImgui

#include <UI/EUIMainWindow.h>

#include "../Ext/ImGUIMainWindow.h"

class EUIMainWindowImgui;
typedef ESmartPtr<EUIMainWindowImgui> EUIMainWindowImguiPtr;

/**ImGui 主窗口 UI 项。*/
class EUIMainWindowImgui : public EUIMainWindow
{
public:
    EUIMainWindowImgui();
    virtual ~EUIMainWindowImgui();

    virtual void tickBegin();
    virtual void tick();
    virtual void tickEnd();

    /**请求重置为默认停靠布局(下一帧生效)。*/
    void resetLayout();

private:
    PluginUIImgui::ImGUIMainWindow m_imguiWindow;
    bool m_imguiInitialized = false;
    bool m_frameStarted = false;
    bool m_closed = false;
};

#endif // H_EUIMainWindowImgui
