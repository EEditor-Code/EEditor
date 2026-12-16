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

private:
    PluginUIImgui::ImGUILogPanel m_panel;
};

#endif // H_EUILogImgui
