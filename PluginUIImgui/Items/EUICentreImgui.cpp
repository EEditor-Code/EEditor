// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "EUICentreImgui.h"

#include "imgui.h"

#include <string>

EUICentreImgui::EUICentreImgui()
{
    // 每个 centre 使用唯一窗口 ID(### 后缀)，多个文档可同时作为中央区域 tab。
    const std::string id = std::to_string(getId());
    m_windowTitle = "Centre " + id + "###Centre_" + id;
}

EUICentreImgui::~EUICentreImgui() = default;

const EString& EUICentreImgui::getWindowTitle() const
{
    return m_windowTitle;
}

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
    m_panel.draw(m_windowTitle.c_str());
}

void EUICentreImgui::tickEnd()
{
}
