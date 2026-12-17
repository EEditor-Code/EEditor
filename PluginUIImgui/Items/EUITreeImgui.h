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

private:
    PluginUIImgui::ImGUITreePanel m_panel;
};

#endif // H_EUITreeImgui
