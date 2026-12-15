// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "ImGUIEditorLayout.h"

#include "ImGUIMenu.h"
#include "ImGUIToolBar.h"
#include "ImGUITheme.h"

#include "imgui.h"
#include "imgui_internal.h" // DockBuilder: 内部 API, 仅在本文件使用

namespace PluginUIImgui
{

namespace
{

void buildDefaultLayout(ImGuiID dockId, const ImVec2& size)
{
    ImGui::DockBuilderRemoveNode(dockId);
    ImGui::DockBuilderAddNode(dockId, ImGuiDockNodeFlags_DockSpace);
    ImGui::DockBuilderSetNodeSize(dockId, size);

    ImGuiID center = dockId;
    const ImGuiID left = ImGui::DockBuilderSplitNode(
        center, ImGuiDir_Left, 0.22f, nullptr, &center);
    const ImGuiID right = ImGui::DockBuilderSplitNode(
        center, ImGuiDir_Right, 0.28f, nullptr, &center);
    const ImGuiID bottom = ImGui::DockBuilderSplitNode(
        center, ImGuiDir_Down, 0.25f, nullptr, &center);

    ImGui::DockBuilderDockWindow("Hierarchy", left);
    ImGui::DockBuilderDockWindow("Inspector", right);
    ImGui::DockBuilderDockWindow("Log", bottom);
    ImGui::DockBuilderFinish(dockId);
}

} // namespace

void ImGUIEditorLayout::draw()
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const ImGuiStyle& style = ImGui::GetStyle();

    float menuHeight = ImGUIMenu::menuBarHeight();
    if (menuHeight <= 0.0f)
    {
        menuHeight = ImGUITheme::dp(26.0f);
    }
    float toolbarHeight = ImGUIToolBar::toolbarHeight();
    if (toolbarHeight <= 0.0f)
    {
        toolbarHeight = ImGUITheme::dp(32.0f);
    }

    ImGui::SetNextWindowPos(ImVec2(
        viewport->Pos.x,
        viewport->Pos.y + menuHeight + toolbarHeight));
    ImGui::SetNextWindowSize(ImVec2(
        ImMax(viewport->Size.x, 1.0f),
        ImMax(viewport->Size.y - menuHeight - toolbarHeight, 1.0f)));
    ImGui::SetNextWindowViewport(viewport->ID);

    const ImGuiWindowFlags hostFlags =
        ImGuiWindowFlags_NoDecoration
        | ImGuiWindowFlags_NoMove
        | ImGuiWindowFlags_NoSavedSettings
        | ImGuiWindowFlags_NoDocking
        | ImGuiWindowFlags_NoBringToFrontOnFocus
        | ImGuiWindowFlags_NoNavFocus
        | ImGuiWindowFlags_NoBackground;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("##EEditorDockHost", nullptr, hostFlags);
    ImGui::PopStyleVar(3);

    const ImGuiID dockId = ImGui::GetID("EEditorDockSpace");
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const bool hasSavedLayout = ImGui::DockBuilderGetNode(dockId) != nullptr;
    if (!hasSavedLayout && avail.x > 1.0f && avail.y > 1.0f)
    {
        // DockBuilder 必须在节点提交(DockSpace)之前运行。
        buildDefaultLayout(dockId, avail);
    }
    ImGui::DockSpace(dockId, ImVec2(0.0f, 0.0f),
                     ImGuiDockNodeFlags_PassthruCentralNode);
    ImGui::End();

    m_hierarchy.draw();
    m_property.draw();
    m_log.draw();
}

} // namespace PluginUIImgui
