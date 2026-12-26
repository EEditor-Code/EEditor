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

    /**按需渲染调度入口(主线程轮询委托每次调用):
     *  空闲时只泵事件不渲染; 需要时(输入/外部请求/连续模式/救援唤醒)才推进一帧。
     *  返回 false 表示窗口已关闭(已请求主循环退出)。*/
    bool pollFrame();

    /**请求一次重绘(任意线程可调)。*/
    void requestRedraw();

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
