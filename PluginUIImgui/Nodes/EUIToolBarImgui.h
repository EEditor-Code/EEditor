#ifndef H_EUIToolBarImgui
#define H_EUIToolBarImgui

#include <UI/EUIToolBar.h>

#include "../Ext/ImGUIToolBar.h"

class EUIToolBarImgui;
typedef ESmartPtr<EUIToolBarImgui> EUIToolBarImguiPtr;

/**ImGui 工具栏 UI 项。*/
class EUIToolBarImgui : public EUIToolBar
{
public:
    EUIToolBarImgui();
    virtual ~EUIToolBarImgui();

    virtual void tickBegin();
    virtual void tick();
    virtual void tickEnd();

private:
    PluginUIImgui::ImGUIToolBar m_imguiToolBar;
};

#endif // H_EUIToolBarImgui
