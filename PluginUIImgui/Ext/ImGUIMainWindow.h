#ifndef H_PLUGIN_UI_IMGUI_MAIN_WINDOW
#define H_PLUGIN_UI_IMGUI_MAIN_WINDOW

#include <memory>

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

    /**处理消息并开始一帧。*/
    bool beginFrame();

    /**绘制 ImGui 内容。*/
    void drawUI();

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
