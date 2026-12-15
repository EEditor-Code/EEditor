// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "ImGUIHierarchyPanel.h"

#include "ImGUIFonts.h"
#include "ImGUITheme.h"
#include "ImGUIWidgets.h"

#include "imgui.h"

#include <cctype>
#include <cfloat>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace PluginUIImgui
{

namespace
{

struct HierarchyNode
{
    const char* name;
    int parent;
    UiIcon icon;
};

const HierarchyNode kNodes[] = {
    {"Scene", -1, UiIcon::Folder},
    {"Assembly", 0, UiIcon::Folder},
    {"Base", 1, UiIcon::Box},
    {"Arm", 1, UiIcon::Box},
    {"Tool", 1, UiIcon::Box},
    {"Camera", 0, UiIcon::Camera},
    {"Lights", 0, UiIcon::Lightbulb},
    {"Sun", 6, UiIcon::Lightbulb},
    {"Fill", 6, UiIcon::Lightbulb},
};
const int kNodeCount = static_cast<int>(sizeof(kNodes) / sizeof(kNodes[0]));

bool containsIgnoreCase(const char* text, const char* needle)
{
    if (needle == nullptr || *needle == '\0')
    {
        return true;
    }
    if (text == nullptr)
    {
        return false;
    }
    const size_t needleLen = std::strlen(needle);
    for (const char* p = text; *p != '\0'; ++p)
    {
        bool match = true;
        for (size_t i = 0; i < needleLen; ++i)
        {
            const char a = static_cast<char>(
                std::tolower(static_cast<unsigned char>(p[i])));
            const char b = static_cast<char>(
                std::tolower(static_cast<unsigned char>(needle[i])));
            if (a != b)
            {
                match = false;
                break;
            }
        }
        if (match)
        {
            return true;
        }
    }
    return false;
}

bool hasChildren(int index)
{
    for (int i = 0; i < kNodeCount; ++i)
    {
        if (kNodes[i].parent == index)
        {
            return true;
        }
    }
    return false;
}

} // namespace

bool ImGUIHierarchyPanel::isVisible(int index, const char* filter) const
{
    if (filter == nullptr || *filter == '\0')
    {
        return true;
    }
    if (containsIgnoreCase(kNodes[index].name, filter))
    {
        return true;
    }
    for (int i = 0; i < kNodeCount; ++i)
    {
        if (kNodes[i].parent == index && isVisible(i, filter))
        {
            return true;
        }
    }
    return false;
}

void ImGUIHierarchyPanel::drawNode(int index, const char* filter)
{
    const HierarchyNode& node = kNodes[index];
    const bool leaf = !hasChildren(index);

    ImGuiTreeNodeFlags flags =
        ImGuiTreeNodeFlags_OpenOnArrow
        | ImGuiTreeNodeFlags_SpanAvailWidth
        | ImGuiTreeNodeFlags_DrawLinesToNodes;
    if (leaf)
    {
        flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
    }
    if (index == m_selected)
    {
        flags |= ImGuiTreeNodeFlags_Selected;
    }

    if (!leaf)
    {
        const bool expand = m_unfoldRequested
            || (filter != nullptr && *filter != '\0');
        ImGui::SetNextItemOpen(true,
            expand ? ImGuiCond_Always : ImGuiCond_FirstUseEver);
    }

    char label[160];
    if (ImGUIFonts::hasIcons())
    {
        std::snprintf(label, sizeof(label), "%s   %s",
                      uiIcon(node.icon), node.name);
    }
    else
    {
        std::snprintf(label, sizeof(label), "%s", node.name);
    }

    ImGui::PushID(index);
    const bool open = ImGui::TreeNodeEx(
        reinterpret_cast<void*>(static_cast<intptr_t>(index + 1)),
        flags, "%s", label);

    if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
    {
        m_selected = index;
    }

    if (ImGui::BeginPopupContextItem("##HierarchyContext"))
    {
        if (UI::menuItem("Add Child", UiIcon::Add)) {}
        if (UI::menuItem("Delete", UiIcon::Delete)) {}
        if (UI::menuItem("Copy", UiIcon::Copy)) {}
        if (UI::menuItem("Rename", UiIcon::Rename)) {}
        ImGui::EndPopup();
    }

    if (open && !leaf)
    {
        for (int i = 0; i < kNodeCount; ++i)
        {
            if (kNodes[i].parent == index && isVisible(i, filter))
            {
                drawNode(i, filter);
            }
        }
        ImGui::TreePop();
    }
    ImGui::PopID();
}

void ImGUIHierarchyPanel::draw()
{
    ImGui::Begin("Hierarchy");

    if (UI::iconButton("##treeAdd", UiIcon::Add, "Add Child")) {}
    ImGui::SameLine();
    if (UI::iconButton("##treeDelete", UiIcon::Delete, "Delete")) {}
    ImGui::SameLine();
    if (UI::iconButton("##treeDeleteSub", UiIcon::DeleteSubTree, "Delete Sub Tree")) {}
    ImGui::SameLine();
    if (UI::iconButton("##treeCopy", UiIcon::Copy, "Copy")) {}
    ImGui::SameLine();
    if (UI::iconButton("##treeCopySub", UiIcon::CopySubTree, "Copy Sub Tree")) {}
    ImGui::SameLine();
    if (UI::iconButton("##treeUnfold", UiIcon::UnfoldAll, "Unfold All"))
    {
        m_unfoldRequested = true;
    }

    UI::searchField("##HierarchySearch", m_filter,
                    IM_ARRAYSIZE(m_filter), "Search objects...");

    ImGui::BeginChild("##HierarchyTree", ImVec2(0.0f, 0.0f),
                      ImGuiChildFlags_Borders);
    for (int i = 0; i < kNodeCount; ++i)
    {
        if (kNodes[i].parent < 0 && isVisible(i, m_filter))
        {
            drawNode(i, m_filter);
        }
    }
    ImGui::EndChild();

    m_unfoldRequested = false;
    ImGui::End();
}

} // namespace PluginUIImgui
