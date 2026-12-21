// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "ImGUICentrePanel.h"

#include "imgui.h"

namespace PluginUIImgui
{

void ImGUICentrePanel::draw()
{
    // 步骤 1：创建 Centre 停靠窗口(中央区域空白控件)。
    ImGui::Begin("Centre");

    // 步骤 2：留白占位，后续在此承载文档/视图内容。
    ImGui::End();
}

} // namespace PluginUIImgui
