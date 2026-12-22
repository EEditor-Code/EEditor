#ifndef H_EUITreeImgui
#define H_EUITreeImgui

#include <UI/EUITree.h>

#include "../Ext/ImGUITreePanel.h"

class EUITreeImgui;
typedef ESmartPtr<EUITreeImgui> EUITreeImguiPtr;

/**ImGui 层级树面板 UI 项。*/
class EUITreeImgui : public EUITree
{
public:
    EUITreeImgui();
    virtual ~EUITreeImgui();

    virtual void tickBegin();
    virtual void tick();
    virtual void tickEnd();

    virtual void setModel(const EModelPtr& model);

    /**设置面板是否可见(不可见时不提交 ImGui 窗口，对应 tab 消失)。*/
    void setVisible(bool visible);
    /**获取面板是否可见。*/
    bool isVisible() const;

private:
    PluginUIImgui::ImGUITreePanel m_panel;
    bool m_visible = true;
};

#endif // H_EUITreeImgui
