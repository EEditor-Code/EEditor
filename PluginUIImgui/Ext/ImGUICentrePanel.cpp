// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "ImGUICentrePanel.h"

#include "imgui.h"

namespace PluginUIImgui
{

void ImGUICentrePanel::draw(const char* windowTitle)
{
    // 步骤 1：首次绘制时聚焦窗口，使新建文档对应的 tab 自动成为当前页。
    if (m_focusPending)
    {
        ImGui::SetNextWindowFocus();
        m_focusPending = false;
    }

    // 步骤 2：创建 Centre 停靠窗口(中央区域空白控件)。
    ImGui::Begin(windowTitle);

    // 步骤 3：留白占位，后续在此承载文档/视图内容。
    ImGui::End();
}

} // namespace PluginUIImgui
