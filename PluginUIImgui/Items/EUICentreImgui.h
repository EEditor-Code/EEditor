// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_EUICentreImgui
#define H_EUICentreImgui

#include <UI/EUICentre.h>

#include "../Ext/ImGUICentrePanel.h"

class EUICentreImgui;
typedef ESmartPtr<EUICentreImgui> EUICentreImguiPtr;
typedef std::vector<EUICentreImguiPtr> EUICentreImguiList;

/**ImGui 中央区域控件 UI 项。*/
class EUICentreImgui : public EUICentre
{
public:
    EUICentreImgui();
    virtual ~EUICentreImgui();

    virtual void tickBegin();
    virtual void tick();
    virtual void tickEnd();

private:
    PluginUIImgui::ImGUICentrePanel m_panel;
};

#endif // H_EUICentreImgui
