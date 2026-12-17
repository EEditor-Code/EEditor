// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "ImGUITreePanel.h"

#include "ImGUIFonts.h"
#include "ImGUITheme.h"
#include "ImGUIWidgets.h"

#include "imgui.h"

#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace PluginUIImgui
{

namespace
{

bool containsIgnoreCase(const EString& text, const char* needle)
{
    if (needle == nullptr || *needle == '\0')
    {
        return true;
    }
    if (text.empty())
    {
        return false;
    }
    const size_t needleLen = std::strlen(needle);
    if (needleLen > text.size())
    {
        return false;
    }
    for (size_t pos = 0; pos + needleLen <= text.size(); ++pos)
    {
        bool match = true;
        for (size_t i = 0; i < needleLen; ++i)
        {
            const char a = static_cast<char>(std::tolower(
                static_cast<unsigned char>(text[pos + i])));
            const char b = static_cast<char>(std::tolower(
                static_cast<unsigned char>(needle[i])));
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

} // namespace

void ImGUITreePanel::setModel(const EModelPtr& model)
{
    // 步骤 1：保存模型引用，保证绘制期间模型存活。
    m_model = model;

    // 步骤 2：切换模型后清除旧的选择状态。
    m_selectedId = 0;
}

bool ImGUITreePanel::isVisible(EItem* item, const char* filter) const
{
    if (item == nullptr)
    {
        return false;
    }
    if (filter == nullptr || *filter == '\0')
    {
        return true;
    }
    if (containsIgnoreCase(item->getName(), filter))
    {
        return true;
    }
    for (size_t i = 0; i < item->getChildCount(); ++i)
    {
        EItemPtr child = item->getChild(static_cast<int>(i));
        if (child != nullptr && isVisible(child.get(), filter))
        {
            return true;
        }
    }
    return false;
}

void ImGUITreePanel::drawNode(EItem* item, const char* filter)
{
    if (item == nullptr)
    {
        return;
    }

    // 步骤 1：根据节点是否有子节点、是否被选中，准备 TreeNode 标志。
    const bool leaf = item->getChildCount() == 0;
    const int itemId = item->getId();

    ImGuiTreeNodeFlags flags =
        ImGuiTreeNodeFlags_OpenOnArrow
        | ImGuiTreeNodeFlags_SpanAvailWidth
        | ImGuiTreeNodeFlags_FramePadding
        | ImGuiTreeNodeFlags_DrawLinesToNodes;
    if (leaf)
    {
        flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
    }
    if (itemId == m_selectedId)
    {
        flags |= ImGuiTreeNodeFlags_Selected;
    }

    // 步骤 2：按展开请求或搜索过滤状态决定节点初始展开行为。
    if (!leaf)
    {
        const bool expand = m_unfoldRequested
            || (filter != nullptr && *filter != '\0');
        ImGui::SetNextItemOpen(true,
            expand ? ImGuiCond_Always : ImGuiCond_FirstUseEver);
    }

    // 步骤 3：准备带图标或纯文本的显示标签（有子项用 Folder，叶子用 Box）。
    const EString name = item->getName();
    const UiIcon icon = leaf ? UiIcon::Box : UiIcon::Folder;
    char label[256];
    if (ImGUIFonts::hasIcons())
    {
        std::snprintf(label, sizeof(label), "%s   %s",
                      uiIcon(icon), name.c_str());
    }
    else
    {
        std::snprintf(label, sizeof(label), "%s", name.c_str());
    }

    // 步骤 4：绘制树节点，并处理左键选择；
    // 悬停/选中的高亮背景用自绘圆角矩形，颜色保持一致。
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    drawList->ChannelsSplit(2);
    drawList->ChannelsSetCurrent(1);

    // 抑制 ImGui 内置的直角高亮背景。
    const ImVec4 transparent(0.0f, 0.0f, 0.0f, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_Header, transparent);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, transparent);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, transparent);
    ImFont* treeFont = ImGUIFonts::treeFont();
    if (treeFont != nullptr)
    {
        ImGui::PushFont(treeFont, 0.0f);
    }
    ImGui::PushID(itemId);
    const bool open = ImGui::TreeNodeEx(
        reinterpret_cast<void*>(static_cast<intptr_t>(itemId)),
        flags, "%s", label);
    if (treeFont != nullptr)
    {
        ImGui::PopFont();
    }
    ImGui::PopStyleColor(3);

    const bool hovered = ImGui::IsItemHovered();
    // 左键点击选中；右键打开上下文菜单时也选中该节点，保证菜单期间节点高亮不丢失。
    if ((ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
        || ImGui::IsItemClicked(ImGuiMouseButton_Right))
    {
        m_selectedId = itemId;
    }

    if (hovered || itemId == m_selectedId)
    {
        const ImVec2 rectMin = ImGui::GetItemRectMin();
        const ImVec2 rectMax = ImGui::GetItemRectMax();
        drawList->ChannelsSetCurrent(0);
        drawList->AddRectFilled(rectMin, rectMax,
                                ImGui::GetColorU32(ImGuiCol_Header),
                                ImGui::GetStyle().FrameRounding);
    }
    drawList->ChannelsMerge();

    // 步骤 5：绘制节点右键上下文菜单；悬停色与选中色保持一致。
    if (ImGui::BeginPopupContextItem("##HierarchyContext"))
    {
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered,
                              ImGui::GetStyleColorVec4(ImGuiCol_Header));
        if (UI::menuItem("Add Child", UiIcon::Add)) {}
        if (UI::menuItem("Delete", UiIcon::Delete)) {}
        if (UI::menuItem("Copy", UiIcon::Copy)) {}
        if (UI::menuItem("Rename", UiIcon::Rename)) {}
        ImGui::PopStyleColor();
        ImGui::EndPopup();
    }

    // 步骤 6：如果节点已展开，递归绘制通过过滤条件的子节点。
    if (open && !leaf)
    {
        const size_t childCount = item->getChildCount();
        for (size_t i = 0; i < childCount; ++i)
        {
            EItemPtr child = item->getChild(static_cast<int>(i));
            if (child != nullptr && isVisible(child.get(), filter))
            {
                drawNode(child.get(), filter);
            }
        }
        ImGui::TreePop();
    }
    ImGui::PopID();
}

void ImGUITreePanel::draw()
{
    // 步骤 1：创建 Hierarchy 面板窗口。
    ImGui::Begin("Hierarchy");

    // 步骤 2：绘制顶部对象操作按钮。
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

    // 步骤 3：绘制对象过滤搜索框。
    UI::searchField("##HierarchySearch", m_filter,
                    IM_ARRAYSIZE(m_filter), "Search objects...");

    // 步骤 4：创建带边框的树形列表子区域。
    ImGui::BeginChild("##HierarchyTree", ImVec2(0.0f, 0.0f),
                      ImGuiChildFlags_Borders);

    // 步骤 5：从模型根节点开始递归绘制满足过滤条件的对象树。
    if (m_model == nullptr || m_model->getRoot() == nullptr)
    {
        ImGui::TextDisabled("No model");
    }
    else
    {
        EItemPtr root = m_model->getRoot();
        if (isVisible(root.get(), m_filter))
        {
            drawNode(root.get(), m_filter);
        }
    }
    ImGui::EndChild();

    // 步骤 6：结束当前帧的展开请求并关闭面板窗口。
    m_unfoldRequested = false;
    ImGui::End();
}

} // namespace PluginUIImgui
