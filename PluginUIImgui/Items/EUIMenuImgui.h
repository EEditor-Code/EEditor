#ifndef H_EUIMenuImgui
#define H_EUIMenuImgui

#include <UI/EUIMenu.h>

#include "../Ext/ImGUIMenu.h"

class EUIMenuImgui;
typedef ESmartPtr<EUIMenuImgui> EUIMenuImguiPtr;

/**ImGui 菜单 UI 项。*/
class EUIMenuImgui : public EUIMenu
{
public:
    EUIMenuImgui();
    virtual ~EUIMenuImgui();

    virtual void tickBegin();
    virtual void tick();
    virtual void tickEnd();

    /**设置 Windows 菜单面板显隐勾选变化回调。*/
    void setOnVisibilityChanged(const EDelegate<void()>& delegate);
    /**设置 Windows 菜单 Reset Layout 回调。*/
    void setOnResetLayout(const EDelegate<void()>& delegate);

    /**获取 Windows 菜单中各面板的勾选状态。*/
    bool isShowTree() const;
    bool isShowProperty() const;
    bool isShowLog() const;

private:
    PluginUIImgui::ImGUIMenu m_imGuiMenu;
};

#endif // H_EUIMenuImgui
