#ifndef H_PLUGIN_UI_IMGUI_MAIN_WINDOW
#define H_PLUGIN_UI_IMGUI_MAIN_WINDOW

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace PluginUIImgui
{

/**插件自有的 VSG + vsgImGui 主窗口宿主。*/
class ImGUIMainWindow
{
public:
    ImGUIMainWindow();
    ~ImGUIMainWindow();

    ImGUIMainWindow(const ImGUIMainWindow&) = delete;
    ImGUIMainWindow& operator=(const ImGUIMainWindow&) = delete;

    /**创建 vsg 窗口、渲染图与 vsgImGui 集成。*/
    bool initialize();

    /**设置 UI 绘制回调(在 vsgImGui 的 NewFrame 之后、EndFrame 之前调用)。*/
    void setDrawCallback(std::function<void()> callback);

    /**设置中央区域窗口列表(每个 centre 作为一个 tab 停靠到中心节点)。*/
    void setCentreWindows(const std::vector<std::string>& windowNames);

    /**请求重置为默认停靠布局(下一帧生效)。*/
    void resetLayout();

    /**请求一次重绘(任意线程可调; 转发到 VsgSceneUtil 按需渲染请求)。*/
    void requestRedraw();

    /**空闲事件泵: 仅轮询窗口事件并分发给事件处理器(不进入 Vulkan 渲染)。
     *  Windows 实现返回 false 表示窗口/查看器已关闭; Web 实现恒 true(每帧渲染, 无空闲阶段)。*/
    bool pumpEvents();

    /**按需判定: 当前是否需要渲染一帧(输入事件/外部请求/连续模式/交互中/延迟唤醒/ImGui 内部待处理)。
     *  Web 实现恒 true。*/
    bool needsFrame();

    /**推进一帧(完整 VSG 渲染: 获取图像/处理事件/更新/记录提交/呈现)；窗口关闭返回 false。*/
    bool beginFrame();

    /**一帧渲染结束后更新调度状态(收敛帧、休眠唤醒点等)。Web 实现为空操作。*/
    void afterFrame();

    /**结束一帧(由 vsgImGui 在渲染阶段完成，保留接口兼容)。*/
    void endFrame();

    /**主动关闭窗口并释放资源。*/
    void shutdown();

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_MAIN_WINDOW
