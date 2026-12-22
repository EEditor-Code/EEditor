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

    /**设置面板是否可见(不可见时不提交 ImGui 窗口，对应 tab 消失)。*/
    void setVisible(bool visible);
    /**获取面板是否可见。*/
    bool isVisible() const;

private:
    PluginUIImgui::ImGUIPropertyPanel m_panel;
    bool m_visible = true;
};

#endif // H_EUIPropertyImgui
