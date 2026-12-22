#ifndef H_EUILogImgui
#define H_EUILogImgui

#include <UI/EUILog.h>

#include "../Ext/ImGUILogPanel.h"

class EUILogImgui;
typedef ESmartPtr<EUILogImgui> EUILogImguiPtr;

/**ImGui 日志面板 UI 项。*/
class EUILogImgui : public EUILog
{
public:
    EUILogImgui();
    virtual ~EUILogImgui();

    virtual void tickBegin();
    virtual void tick();
    virtual void tickEnd();

    /**设置面板是否可见(不可见时不提交 ImGui 窗口，对应 tab 消失)。*/
    void setVisible(bool visible);
    /**获取面板是否可见。*/
    bool isVisible() const;

private:
    PluginUIImgui::ImGUILogPanel m_panel;
    bool m_visible = true;
};

#endif // H_EUILogImgui
