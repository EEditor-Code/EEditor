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

    /**设置是否存在中央区域对象(决定中心区域是否停靠 Centre 控件)。*/
    void setHasCentre(bool hasCentre);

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
