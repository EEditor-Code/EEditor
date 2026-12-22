// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "ImGUICentrePanel.h"

#include "ImGUIPanelWindow.h"
#include "imgui.h"
#include "imgui_internal.h" // ImGuiDockNode: 判断本窗口是否为当前选中 tab

namespace PluginUIImgui
{

bool ImGUICentrePanel::isActivated() const
{
    return m_activated;
}

bool ImGUICentrePanel::isOpen() const
{
    return m_open;
}

void ImGUICentrePanel::draw(const char* windowTitle)
{
    // 步骤 1：首次绘制时聚焦窗口，使新建文档对应的 tab 自动成为当前页。
    if (m_focusPending)
    {
        ImGui::SetNextWindowFocus();
        m_focusPending = false;
    }

    // 步骤 2：创建 Centre 停靠窗口(中央区域空白控件)；
    // 传入 m_open 使 tab 带关闭按钮(X)，点击后 m_open 变为 false；
    // 窗口类去掉 tab 左侧菜单箭头。
    setPanelWindowClass();
    ImGui::Begin(windowTitle, &m_open);

    // 步骤 3：检测本窗口是否成为当前选中 tab(非激活 → 激活记为一次切换)。
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    ImGuiDockNode* node = window->DockNode;
    const bool isActive = node != nullptr
        ? node->SelectedTabId == window->TabId
        : ImGui::IsWindowFocused();
    m_activated = isActive && !m_wasActive;
    m_wasActive = isActive;

    // 步骤 4：留白占位，后续在此承载文档/视图内容。
    ImGui::End();
}

} // namespace PluginUIImgui
