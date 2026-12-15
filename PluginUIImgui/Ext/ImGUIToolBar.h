#ifndef H_PLUGIN_UI_IMGUI_TOOLBAR
#define H_PLUGIN_UI_IMGUI_TOOLBAR

namespace PluginUIImgui
{

/**ImGui 顶部工具栏。*/
class ImGUIToolBar
{
public:
    ImGUIToolBar();
    ~ImGUIToolBar();

    /**绘制工具栏。*/
    void draw();

    /**上一帧工具栏高度(像素); 0 表示尚未绘制。*/
    static float toolbarHeight();

private:
    static float s_toolbarHeight;
};

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_TOOLBAR
