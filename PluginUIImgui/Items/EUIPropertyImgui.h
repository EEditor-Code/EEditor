#ifndef H_EUIPropertyImgui
#define H_EUIPropertyImgui

#include <UI/EUIProperty.h>

#include "../Ext/ImGUIPropertyPanel.h"

class EUIPropertyImgui;
typedef ESmartPtr<EUIPropertyImgui> EUIPropertyImguiPtr;

/**ImGui 属性面板 UI 项。*/
class EUIPropertyImgui : public EUIProperty
{
public:
    EUIPropertyImgui();
    virtual ~EUIPropertyImgui();

    virtual void tickBegin();
    virtual void tick();
    virtual void tickEnd();

    virtual void setModel(const EModelPtr& model);

private:
    PluginUIImgui::ImGUIPropertyPanel m_panel;
};

#endif // H_EUIPropertyImgui
