#ifndef H_PLUGIN_UI_IMGUI_MENU
#define H_PLUGIN_UI_IMGUI_MENU

namespace PluginUIImgui
{

/**ImGui 菜单实现类，当前占位。*/
class ImGUIMenu
{
public:
    ImGUIMenu();
    ~ImGUIMenu();

    /**绘制顶部主菜单栏。*/
    void draw();

    /**获取上一帧主菜单栏高度。*/
    static float menuBarHeight();

private:
    /**File -> New 菜单项响应函数。*/
    void onNew();

    static float s_menuBarHeight;
    bool m_showTree = true;
    bool m_showProperty = true;
    bool m_showLog = true;
};

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_MENU
