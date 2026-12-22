// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "WebConfigPanel.h"

#include "WebBridge.h"
#include "WebConfigModel.h"

#include <ECommonDefines.h>

#include "imgui.h"

#include <cfloat>

WebConfigPanel::WebConfigPanel()
{
    m_type = "WebConfigPanel";
    setName("WebConfigPanel");
}

WebConfigPanel::~WebConfigPanel() = default;

void WebConfigPanel::tick()
{
    if (ImGui::GetCurrentContext() == nullptr)
    {
        return;
    }

    WebConfigModel& model = WebConfigModel::instance();

    ImGui::Begin("Web Config");

    if (model.hasSchema())
    {
        ImGui::Text("Project: %s", model.projectName().c_str());
        ImGui::Text("Parameters: %d", model.paramCount());
    }
    else
    {
        ImGui::TextDisabled("Waiting for daemon / schema...");
    }

    if (model.previewCount() > 0)
    {
        ImGui::TextColored(ImVec4(0.54f, 0.82f, 0.52f, 1.0f),
                           "Preview connected: %d", model.previewCount());
    }
    else
    {
        ImGui::TextColored(ImVec4(0.80f, 0.65f, 0.0f, 1.0f),
                           "Preview: not connected");
    }

    if (model.isDirty())
    {
        ImGui::TextColored(ImVec4(0.80f, 0.65f, 0.0f, 1.0f),
                           "State: Modified (unsaved)");
    }
    else
    {
        ImGui::TextColored(ImVec4(0.54f, 0.82f, 0.52f, 1.0f),
                           "State: Synced");
    }

    ImGui::Separator();

    const bool picking = model.isPickMode();
    if (picking)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.22f, 0.58f, 1.0f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.30f, 0.64f, 1.0f, 1.0f));
    }
    if (ImGui::Button(picking ? "Stop Picking" : "Pick Element", ImVec2(-FLT_MIN, 0.0f)))
    {
        model.setPickMode(!picking);
    }
    if (picking)
    {
        ImGui::PopStyleColor(2);
    }
    const float spacing = ImGui::GetStyle().ItemSpacing.x;
    const float halfWidth = (ImGui::GetContentRegionAvail().x - spacing) * 0.5f;
    if (ImGui::Button("Apply", ImVec2(halfWidth, 0.0f)))
    {
        model.applyChanges();
    }
    ImGui::SameLine();
    if (ImGui::Button("Reload", ImVec2(halfWidth, 0.0f)))
    {
        model.reloadFromDaemon();
    }

    ImGui::Separator();
    ImGui::TextWrapped("%s", model.lastMessage().c_str());

    const std::string diff = model.lastDiff();
    if (!diff.empty())
    {
        ImGui::Spacing();
        ImGui::TextDisabled("Last diff:");
        ImGui::BeginChild("##WebConfigDiff", ImVec2(0.0f, 64.0f),
                          ImGuiChildFlags_Borders);
        ImGui::TextUnformatted(diff.c_str());
        ImGui::EndChild();
    }

    ImGui::End();
}
