#ifndef H_PLUGIN_UI_IMGUI_MAIN_WINDOW
#define H_PLUGIN_UI_IMGUI_MAIN_WINDOW

#include <memory>
#include <string>
#include <vector>

namespace PluginUIImgui
{

/**插件自有的 Win32 + Vulkan ImGui 主窗口。*/
class ImGUIMainWindow
{
public:
    ImGUIMainWindow();
    ~ImGUIMainWindow();

    ImGUIMainWindow(const ImGUIMainWindow&) = delete;
    ImGUIMainWindow& operator=(const ImGUIMainWindow&) = delete;

    /**创建窗口和图形资源。*/
    bool initialize();

    /**设置中央区域窗口列表(每个 centre 作为一个 tab 停靠到中心节点)。*/
    void setCentreWindows(const std::vector<std::string>& windowNames);

    /**请求重置为默认停靠布局(下一帧生效)。*/
    void resetLayout();

    /**处理消息并开始一帧。*/
    bool beginFrame();

    /**结束一帧并提交渲染。*/
    void endFrame();

    /**主动关闭窗口并释放资源。*/
    void shutdown();

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_MAIN_WINDOW
