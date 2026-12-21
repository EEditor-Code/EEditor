// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "EUICentreImgui.h"

#include "imgui.h"

EUICentreImgui::EUICentreImgui() = default;

EUICentreImgui::~EUICentreImgui() = default;

void EUICentreImgui::tickBegin()
{
}

void EUICentreImgui::tick()
{
    // 窗口关闭时根节点的 tickBegin 已销毁 ImGui 上下文，本帧不再绘制。
    if (ImGui::GetCurrentContext() == nullptr)
    {
        return;
    }
    m_panel.draw();
}

void EUICentreImgui::tickEnd()
{
}
