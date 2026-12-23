#ifndef H_EUIMainWindowImgui
#define H_EUIMainWindowImgui

#include <UI/EUIMainWindow.h>

#include "../Ext/ImGUIMainWindow.h"

#include <functional>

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

    /**设置 UI 绘制回调(在 vsgImGui NewFrame 之后、EndFrame 之前调用)。*/
    void setDrawCallback(std::function<void()> callback);

    /**请求重置为默认停靠布局(下一帧生效)。*/
    void resetLayout();

private:
    PluginUIImgui::ImGUIMainWindow m_imguiWindow;
    bool m_imguiInitialized = false;
    bool m_frameStarted = false;
    bool m_closed = false;
};

#endif // H_EUIMainWindowImgui
