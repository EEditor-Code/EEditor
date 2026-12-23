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

    /**推进一帧(处理事件/更新/记录提交/呈现)；窗口关闭返回 false。*/
    bool beginFrame();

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
