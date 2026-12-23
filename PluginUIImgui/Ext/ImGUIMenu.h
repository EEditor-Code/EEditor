#ifndef H_PLUGIN_UI_IMGUI_MENU
#define H_PLUGIN_UI_IMGUI_MENU

#include <Delegate/delegate.h>

#include "ImGUIPluginDialog.h"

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

    /**设置 Windows 菜单面板显隐勾选变化回调。*/
    void setOnVisibilityChanged(const EDelegate<void()>& delegate);
    /**设置 Windows 菜单 Reset Layout 回调。*/
    void setOnResetLayout(const EDelegate<void()>& delegate);

    /**获取 Windows 菜单中各面板的勾选状态。*/
    bool isShowTree() const;
    bool isShowProperty() const;
    bool isShowLog() const;

private:
    using EDelegateVisibility = EDelegate<void()>;

    /**File -> New 菜单项响应函数。*/
    void onNew();
    /**通知面板显隐勾选已变化。*/
    void notifyVisibilityChanged();

    static float s_menuBarHeight;
    bool m_showTree = true;
    bool m_showProperty = true;
    bool m_showLog = true;
    EDelegateVisibility m_onVisibilityChanged;
    EDelegateVisibility m_onResetLayout;

    /**Setting → Plugins 弹出的插件列表对话框(独立类, 见 ImGUIPluginDialog)。*/
    ImGUIPluginDialog m_pluginDialog;
};

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_MENU
