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

private:
    PluginUIImgui::ImGUIMenu m_imGuiMenu;
};

#endif // H_EUIMenuImgui
