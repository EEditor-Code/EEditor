// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "ImGUITree.h"

#include "ImGUIFonts.h"
#include "ImGUIPanelWindow.h"
#include "ImGUITheme.h"
#include "ImGUIWidgets.h"

#include <Document/EManager.h>
#include <ECommonDefines.h>

#include "imgui.h"
#include "imgui_internal.h" // ClearActiveID / ClosePopupToLevel: 关闭 Add 子菜单

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace PluginUIImgui
{

namespace
{

using namespace ImGUITheme;

const char* const kChangeParentTooltip =
    "Move selected nodes under the last selected node (new parent)";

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

/* ==== Add 弹出菜单数据: 从 EManager 类型树读取 ==== */

struct AddMenuEntry
{
    UiIcon icon;
    EString label;
};

struct AddMenuGroup
{
    EString title;
    std::vector<AddMenuEntry> entries;
};

/**遍历 EManager 类型树，按插件分组收集通过搜索过滤的 ENode 子类。*/
void collectAddTypeGroups(std::vector<AddMenuGroup>& groups, const char* filter)
{
    EManager* manager = EManager::instance();
    if (manager == nullptr)
    {
        return;
    }
    ENodePtr typeRoot = manager->getTypeRoot();
    if (typeRoot == nullptr)
    {
        return;
    }

    // 把类型条目追加到同名分组(不存在则新建)。
    auto appendEntry = [&](const EString& groupTitle, const EString& typeName)
    {
        if (!containsIgnoreCase(typeName, filter))
        {
            return;
        }
        AddMenuEntry entry;
        entry.label = typeName;
        entry.icon = manager->isTypeOf(typeName, "EUIBase")
            ? UiIcon::Folder : UiIcon::Box;

        for (AddMenuGroup& group : groups)
        {
            if (group.title == groupTitle)
            {
                group.entries.push_back(entry);
                return;
            }
        }
        AddMenuGroup group;
        group.title = groupTitle;
        group.entries.push_back(entry);
        groups.push_back(group);
    };

    for (size_t g = 0; g < typeRoot->getChildCount(); ++g)
    {
        ENodePtr pluginNode = typeRoot->getChild(static_cast<int>(g));
        if (pluginNode == nullptr)
        {
            continue;
        }

        const EString nodeName = pluginNode->getName();
        if (manager->isTypeOf(nodeName, "ENode"))
        {
            // TypeRoot 下直接注册的类型(如 ENode 基类)，归入 LibCommon 分组。
            appendEntry("LibCommon", nodeName);
            continue;
        }

        for (size_t i = 0; i < pluginNode->getChildCount(); ++i)
        {
            ENodePtr typeNode = pluginNode->getChild(static_cast<int>(i));
            if (typeNode == nullptr)
            {
                continue;
            }
            const EString typeName = typeNode->getName();
            if (!manager->isTypeOf(typeName, "ENode"))
            {
                continue;
            }
            appendEntry(nodeName, typeName);
        }
    }
}

float addEntryWidth(const AddMenuEntry& entry)
{
    float width = dp(16.0f) + ImGui::CalcTextSize(entry.label.c_str()).x;
    if (ImGUIFonts::hasIcons())
    {
        width += ImGui::CalcTextSize(uiIcon(entry.icon)).x + dp(4.0f);
    }
    return width;
}

bool drawAddMenuEntry(const AddMenuEntry& entry, float width, float rowHeight)
{
    // 步骤 1：用隐形按钮占位，并记录当前行位置与悬停/按下状态。
    ImGui::PushID(entry.label.c_str());
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const bool clicked = ImGui::InvisibleButton("##row", ImVec2(width, rowHeight));
    const bool highlighted = ImGui::IsItemHovered() || ImGui::IsItemActive();

    // 步骤 2：悬停/按下时绘制灰色系圆角高亮背景。
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    if (highlighted)
    {
        drawList->AddRectFilled(
            pos, ImVec2(pos.x + width, pos.y + rowHeight),
            u32(tokens().buttonHover), dp(4.0f));
    }

    // 步骤 3：绘制左侧图标与文本标签。
    const ImU32 textColor = ImGui::GetColorU32(ImGuiCol_Text);
    const float textY = pos.y
        + (rowHeight - ImGui::CalcTextSize(entry.label.c_str()).y) * 0.5f;
    float x = pos.x + dp(8.0f);
    if (ImGUIFonts::hasIcons())
    {
        ImFont* iconFont = ImGUIFonts::treeFont();
        if (iconFont == nullptr)
        {
            iconFont = ImGui::GetFont();
        }
        drawList->AddText(iconFont, ImGui::GetFontSize(),
                          ImVec2(x, textY), textColor, uiIcon(entry.icon));
        x += ImGui::CalcTextSize(uiIcon(entry.icon)).x + dp(4.0f);
    }
    drawList->AddText(ImVec2(x, textY), textColor, entry.label.c_str());

    ImGui::PopID();
    return clicked;
}

void drawAddGroupHeader(const char* title, float width)
{
    // 步骤 1：绘制分组标题(次要文字颜色)。
    ImGui::PushStyleColor(ImGuiCol_Text, tokens().textSecondary);
    ImGui::TextUnformatted(title);
    ImGui::PopStyleColor();

    // 步骤 2：在标题右侧绘制分隔线，与标题同一行。
    const ImVec2 textMin = ImGui::GetItemRectMin();
    const ImVec2 textMax = ImGui::GetItemRectMax();
    const float lineY = (textMin.y + textMax.y) * 0.5f;
    const float lineStartX = textMax.x + dp(8.0f);
    const float lineEndX = textMin.x + width;
    if (lineStartX < lineEndX)
    {
        ImGui::GetWindowDrawList()->AddLine(
            ImVec2(lineStartX, lineY), ImVec2(lineEndX, lineY),
            u32(tokens().border), 1.0f);
    }

    // 步骤 3：留出标题与条目之间的间距。
    ImGui::Dummy(ImVec2(width, dp(2.0f)));
}

} // namespace

bool ImGUITree::drawAddPopup()
{
    // 步骤 1：从 EManager 类型树收集按插件分组的类型条目(按搜索词过滤)。
    std::vector<AddMenuGroup> groups;
    collectAddTypeGroups(groups, m_addSearch);

    // 步骤 2：计算弹窗内容宽度(最大条目宽度与最小宽度取较大值)。
    float contentWidth = dp(240.0f);
    for (const AddMenuGroup& group : groups)
    {
        for (const AddMenuEntry& entry : group.entries)
        {
            const float entryWidth = addEntryWidth(entry);
            if (entryWidth > contentWidth)
            {
                contentWidth = entryWidth;
            }
        }
    }

    // 步骤 3：顶部搜索框。
    const ImGuiStyle& style = ImGui::GetStyle();
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, dp(8.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(dp(28.0f), style.FramePadding.y));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, tokens().canvas);
    ImGui::SetNextItemWidth(contentWidth);
    ImGui::InputTextWithHint("##AddSearch", "Start typing to search...",
                             m_addSearch, IM_ARRAYSIZE(m_addSearch));
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);

    const ImVec2 searchMin = ImGui::GetItemRectMin();
    const ImVec2 searchMax = ImGui::GetItemRectMax();
    if (ImGUIFonts::hasIcons())
    {
        const char* glyph = uiIcon(UiIcon::Search);
        ImFont* iconFont = ImGUIFonts::treeFont();
        if (iconFont == nullptr)
        {
            iconFont = ImGui::GetFont();
        }
        const ImVec2 glyphSize = ImGui::CalcTextSize(glyph);
        ImGui::GetWindowDrawList()->AddText(
            iconFont, ImGui::GetFontSize(),
            ImVec2(searchMin.x + dp(8.0f),
                   searchMin.y + (searchMax.y - searchMin.y - glyphSize.y) * 0.5f),
            u32(tokens().textSecondary), glyph);
    }
    ImGui::Dummy(ImVec2(contentWidth, dp(4.0f)));

    // 步骤 4：按 plugin 分组竖向绘制条目。
    const float rowHeight = ImGui::GetFontSize() + dp(10.0f);
    bool hasGroup = false;
    bool chosen = false;
    for (const AddMenuGroup& group : groups)
    {
        if (hasGroup)
        {
            ImGui::Dummy(ImVec2(contentWidth, dp(4.0f)));
        }
        hasGroup = true;

        drawAddGroupHeader(group.title.c_str(), contentWidth);
        for (const AddMenuEntry& entry : group.entries)
        {
            if (drawAddMenuEntry(entry, contentWidth, rowHeight))
            {
                createAddNode(entry.label);
                chosen = true;
            }
        }
    }

    if (!hasGroup)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, tokens().textDisabled);
        ImGui::TextUnformatted("No matching types");
        ImGui::PopStyleColor();
    }
    return chosen;
}

void ImGUITree::scheduleAddPopup(int parentId, const ImVec2& pos)
{
    m_addParentId = parentId;
    m_addPopupPos = pos;
    m_addSearch[0] = '\0';
    m_pendingAddPopupOpen = true;
}

ENodePtr ImGUITree::resolveAddParent() const
{
    if (m_model == nullptr)
    {
        return nullptr;
    }

    // 优先挂到打开弹窗时确定的父节点；失效或无父节点时回退到模型根节点。
    if (m_addParentId != 0)
    {
        ENodePtr parent = m_model->getNodeById(m_addParentId);
        if (parent != nullptr)
        {
            return parent;
        }
    }
    return m_model->getRoot();
}

void ImGUITree::createAddNode(const EString& typeName)
{
    EManager* manager = EManager::instance();
    if (manager == nullptr)
    {
        return;
    }

    ENodePtr parent = resolveAddParent();
    if (parent == nullptr)
    {
        return;
    }

    ENodePtr newNode = manager->newNode(typeName);
    if (newNode == nullptr)
    {
        ELOG_WARN("ImGUITree: create type '%s' failed", typeName.c_str());
        return;
    }

    // 统一以所选类型名为前缀命名(工厂创建的 UI 类未走 construct_autogen，
    // meta 类名可能为空或默认 "ENode")。
    newNode->setName(typeName + "_" + std::to_string(newNode->getId()));

    // 直接完成本次新增。
    if (!parent->addChild(newNode))
    {
        ELOG_ERROR("ImGUITree: add child '%s' to '%s' failed",
                   newNode->getName().c_str(), parent->getName().c_str());
        return;
    }

    selectOnly(newNode->getId());
    m_forceOpenId = parent->getId();

    ELOG_INFO("ImGUITree: add '%s' under '%s'",
              newNode->getName().c_str(), parent->getName().c_str());

    // 函数最后通知模型记录新增命令(ECmdAddNode 创建与入栈在 EModel::OnAddChild 内)。
    const int index = parent->getChildIndex(newNode);
    m_model->OnAddChild(parent, newNode, index);
}

void ImGUITree::requestDelete(PendingDelete mode)
{
    if (mode == PendingDelete::None)
    {
        return;
    }
    m_pendingDelete = mode;
}

void ImGUITree::processPendingDelete()
{
    const PendingDelete pending = m_pendingDelete;
    m_pendingDelete = PendingDelete::None;
    if (pending == PendingDelete::None || m_model == nullptr)
    {
        return;
    }

    if (pending == PendingDelete::Selected)
    {
        m_model->OnDeleteSelection();
    }
    else if (pending == PendingDelete::SelectionWithSubNodes)
    {
        m_model->OnDeleteSelectionWithSubNodes();
    }
    pruneSelectionAfterDelete();
}

bool ImGUITree::isNodeSelected(int itemId) const
{
    return std::find(m_selectedIds.begin(), m_selectedIds.end(), itemId)
        != m_selectedIds.end();
}

void ImGUITree::selectOnly(int itemId)
{
    m_selectedIds.clear();
    if (itemId != 0)
    {
        m_selectedIds.push_back(itemId);
    }
    notifySelectionChanged();
}

void ImGUITree::toggleNodeSelection(int itemId)
{
    auto it = std::find(m_selectedIds.begin(), m_selectedIds.end(), itemId);
    if (it != m_selectedIds.end())
    {
        m_selectedIds.erase(it);
    }
    else if (itemId != 0)
    {
        m_selectedIds.push_back(itemId);
    }
    notifySelectionChanged();
}

int ImGUITree::lastSelectedId() const
{
    return m_selectedIds.empty() ? 0 : m_selectedIds.back();
}

void ImGUITree::notifySelectionChanged()
{
    if (m_model == nullptr)
    {
        return;
    }

    std::vector<ENodePtr> selectedNodes;
    selectedNodes.reserve(m_selectedIds.size());
    for (int itemId : m_selectedIds)
    {
        ENodePtr item = m_model->getNodeById(itemId);
        if (item != nullptr)
        {
            selectedNodes.push_back(item);
        }
    }
    m_model->OnSelectionChanged(selectedNodes);
}

void ImGUITree::pruneSelectionAfterDelete()
{
    if (m_model == nullptr)
    {
        m_selectedIds.clear();
        return;
    }
    std::vector<int> kept;
    kept.reserve(m_selectedIds.size());
    for (int id : m_selectedIds)
    {
        if (m_model->getNodeById(id) != nullptr)
        {
            kept.push_back(id);
        }
    }
    m_selectedIds.swap(kept);
    notifySelectionChanged();
}

void ImGUITree::setModel(const EModelPtr& model)
{
    // 步骤 1：保存模型引用，保证绘制期间模型存活。
    m_model = model;

    // 步骤 2：切换模型后清除旧的选择状态，并同步给模型。
    m_selectedIds.clear();
    cancelRename();
    notifySelectionChanged();
}

bool ImGUITree::isNodeNameReadOnly(ENode* item) const
{
    if (item == nullptr)
    {
        return true;
    }
    ENodeMetaPtr meta = item->getOrCreatMeta();
    if (meta == nullptr)
    {
        return false;
    }
    ENodeMetaPropertyPtr nameProp = meta->getProperty("m_name");
    return nameProp != nullptr && nameProp->ifReadOnly;
}

void ImGUITree::commitRename(ENode* item)
{
    const int renameId = m_renamingNodeId;
    m_renamingNodeId = 0;
    m_renameFocusPending = false;
    if (item == nullptr || item->getId() != renameId)
    {
        m_renameBuffer[0] = '\0';
        return;
    }
    if (isNodeNameReadOnly(item))
    {
        m_renameBuffer[0] = '\0';
        return;
    }
    std::string raw(m_renameBuffer);
    size_t begin = 0;
    while (begin < raw.size()
           && std::isspace(static_cast<unsigned char>(raw[begin])))
    {
        ++begin;
    }
    size_t end = raw.size();
    while (end > begin
           && std::isspace(static_cast<unsigned char>(raw[end - 1])))
    {
        --end;
    }
    const EString newName = raw.substr(begin, end - begin);
    m_renameBuffer[0] = '\0';
    if (newName.empty())
    {
        return;
    }
    const EString oldName = item->getName();
    if (newName == oldName)
    {
        return;
    }
    ENodeMetaPtr meta = item->getOrCreatMeta();
    ENodeMetaPropertyPtr nameProp = meta != nullptr
        ? meta->getProperty("m_name") : nullptr;
    if (nameProp != nullptr)
    {
        if (!nameProp->ifReadOnly)
        {
            nameProp->setPropertyValueAndNotify(EVariant(newName));
        }
    }
    else
    {
        item->setName(newName);
    }
    ELOG_INFO("ImGUITree: rename item %d '%s' -> '%s'",
              renameId, oldName.c_str(), newName.c_str());
}

void ImGUITree::cancelRename()
{
    m_renamingNodeId = 0;
    m_renameFocusPending = false;
    m_renameBuffer[0] = '\0';
}

bool ImGUITree::isVisible(ENode* item, const char* filter) const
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
        ENodePtr child = item->getChild(static_cast<int>(i));
        if (child != nullptr && isVisible(child.get(), filter))
        {
            return true;
        }
    }
    return false;
}

void ImGUITree::drawNode(ENode* item, const char* filter)
{
    if (item == nullptr)
    {
        return;
    }

    // 步骤 1：根据节点是否有子节点、是否被选中，准备 TreeNode 标志。
    const bool leaf = item->getChildCount() == 0;
    const int itemId = item->getId();
    const bool renaming = (itemId == m_renamingNodeId);

    ImGuiTreeNodeFlags flags =
        ImGuiTreeNodeFlags_OpenOnArrow
        | ImGuiTreeNodeFlags_SpanAvailWidth
        | ImGuiTreeNodeFlags_FramePadding
        | ImGuiTreeNodeFlags_DrawLinesToNodes;
    if (leaf)
    {
        flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
    }
    if (isNodeSelected(itemId))
    {
        flags |= ImGuiTreeNodeFlags_Selected;
    }

    // 步骤 2：按搜索过滤状态决定节点初始展开行为。
    if (!leaf)
    {
        const bool expand = (filter != nullptr && *filter != '\0');
        ImGui::SetNextItemOpen(true,
            expand ? ImGuiCond_Always : ImGuiCond_FirstUseEver);
        if (itemId == m_forceOpenId)
        {
            ImGui::SetNextItemOpen(true, ImGuiCond_Always);
        }
    }

    // 步骤 3：准备带图标或纯文本的显示标签（有子项用 Folder，叶子用 Box）。
    // 正在重命名的节点标签留空，名称位置由下方 InputText 替代。
    const EString name = item->getName();
    const UiIcon icon = leaf ? UiIcon::Box : UiIcon::Folder;
    char label[256];
    if (renaming)
    {
        label[0] = '\0';
    }
    else if (ImGUIFonts::hasIcons())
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
    if (renaming)
    {
        ImGui::SetNextItemAllowOverlap();
    }
    ImGui::PushID(itemId);
    const bool open = ImGui::TreeNodeEx(
        reinterpret_cast<void*>(static_cast<intptr_t>(itemId)),
        flags, "%s", label);
    const ImVec2 cursorAfterNode = ImGui::GetCursorScreenPos();
    if (treeFont != nullptr)
    {
        ImGui::PopFont();
    }
    ImGui::PopStyleColor(3);

    // 新建子项后强制展开其父节点(一次性)。
    if (itemId == m_forceOpenId)
    {
        m_forceOpenId = 0;
    }

    const ImVec2 nodeRectMin = ImGui::GetItemRectMin();
    const ImVec2 nodeRectMax = ImGui::GetItemRectMax();
    const bool hovered = ImGui::IsItemHovered();
    // 左键点击：按住 Ctrl 切换多选，否则单选；
    // 右键打开上下文菜单时，未选中节点则改为单选，已选中节点保持多选状态。
    const bool leftClicked = !renaming && ImGui::IsItemClicked()
        && !ImGui::IsItemToggledOpen();
    const bool rightClicked = !renaming
        && ImGui::IsItemClicked(ImGuiMouseButton_Right);
    if (leftClicked)
    {
        if (ImGui::GetIO().KeyCtrl)
        {
            toggleNodeSelection(itemId);
        }
        else if (!isNodeSelected(itemId))
        {
            selectOnly(itemId);
        }
        else
        {
            // 按住已选中节点时先不收敛单选，便于多选拖拽；
            // 若鼠标释放时未发生拖拽，再在 draw() 中收敛为该节点单选。
            m_pendingClickCollapseId = itemId;
        }
    }
    if (rightClicked && !isNodeSelected(itemId))
    {
        selectOnly(itemId);
    }
    if (rightClicked)
    {
        // 右键节点作为上下文菜单 Add Child 子菜单的默认父节点。
        m_addParentId = itemId;
        m_addSearch[0] = '\0';
    }

    const bool nodeSelected = isNodeSelected(itemId);
    if (hovered || nodeSelected)
    {
        // 与菜单配色一致：选中蓝色、悬停灰色 #3F3F46、选中悬停亮蓝 #17618F。
        const ImVec4 bgColor = nodeSelected
            ? (hovered ? tokens().selectionHover : tokens().selection)
            : tokens().buttonHover;
        drawList->ChannelsSetCurrent(0);
        drawList->AddRectFilled(nodeRectMin, nodeRectMax,
                                u32(bgColor),
                                ImGui::GetStyle().FrameRounding);
    }
    drawList->ChannelsMerge();

    // 步骤 4.2：重命名节点的行内编辑框(图标 + InputText 覆盖名称位置)。
    if (renaming)
    {
        float inputX = nodeRectMin.x + ImGui::GetTreeNodeToLabelSpacing();
        const float rowHeight = nodeRectMax.y - nodeRectMin.y;
        if (ImGUIFonts::hasIcons())
        {
            const char* glyph = uiIcon(icon);
            ImFont* iconFont = ImGUIFonts::treeFont();
            if (iconFont == nullptr)
            {
                iconFont = ImGui::GetFont();
            }
            const float fontSize = ImGui::GetFontSize();
            const ImVec2 glyphSize = ImGui::CalcTextSize(glyph);
            drawList->AddText(
                iconFont, fontSize,
                ImVec2(inputX, nodeRectMin.y + (rowHeight - fontSize) * 0.5f),
                ImGui::GetColorU32(ImGuiCol_Text), glyph);
            inputX += glyphSize.x + dp(4.0f);
        }
        const float inputWidth = std::max(
            dp(40.0f), nodeRectMax.x - inputX - dp(4.0f));
        const float inputHeight = ImGui::GetFrameHeight();
        const float inputY = nodeRectMin.y
            + (rowHeight - inputHeight) * 0.5f;
        ImGui::SetCursorScreenPos(ImVec2(inputX, inputY));
        ImGui::SetNextItemWidth(inputWidth);
        if (m_renameFocusPending)
        {
            ImGui::SetWindowFocus();
            ImGui::SetKeyboardFocusHere();
            ImGui::ActivateItemByID(ImGui::GetID("##renameInput"));
            m_renameFocusPending = false;
        }
        const ImGuiInputTextFlags inputFlags =
            ImGuiInputTextFlags_EnterReturnsTrue
            | ImGuiInputTextFlags_AutoSelectAll;
        const bool enterPressed = ImGui::InputText(
            "##renameInput", m_renameBuffer, sizeof(m_renameBuffer),
            inputFlags);
        const bool deactivated = ImGui::IsItemDeactivated();
        const bool escPressed = ImGui::IsKeyPressed(ImGuiKey_Escape, false);
        if (escPressed)
        {
            cancelRename();
        }
        else if (enterPressed || deactivated)
        {
            commitRename(item);
        }
        ImGui::SetCursorScreenPos(cursorAfterNode);
    }

    // 步骤 4.5：拖拽换父节点：目标检测与拖拽源(仅选中节点可拖拽)。
    if (!renaming)
    {
        auto isPayloadAcceptable = [&](const ImGuiPayload* payload) -> bool
        {
            if (payload == nullptr || payload->Data == nullptr
                || payload->DataSize <= 0
                || payload->DataSize % static_cast<int>(sizeof(int)) != 0)
            {
                return false;
            }
            const int count = payload->DataSize / static_cast<int>(sizeof(int));
            const int* ids = static_cast<const int*>(payload->Data);
            for (int i = 0; i < count; ++i)
            {
                if (ids[i] == itemId || m_model == nullptr)
                {
                    return false;
                }
                ENodePtr src = m_model->getNodeById(ids[i]);
                if (src == nullptr)
                {
                    return false;
                }
                ENode* cur = item;
                int guard = 0;
                while (cur != nullptr && guard++ < 1000)
                {
                    if (cur == src.get())
                    {
                        return false; // 目标是被拖节点的后代，防成环
                    }
                    cur = cur->getParentCount() > 0 ? cur->getParent(0) : nullptr;
                }
            }
            return true;
        };

        ImGuiContext& g = *GImGui;
        const ImGuiLastItemData savedItemData = g.LastItemData;

        if (ImGui::BeginDragDropTarget())
        {
            const ImGuiPayload* peek = ImGui::GetDragDropPayload();
            if (peek != nullptr && peek->IsDataType("EE_TREE_SELECTION")
                && isPayloadAcceptable(peek))
            {
                const ImGuiPayload* accepted = ImGui::AcceptDragDropPayload(
                    "EE_TREE_SELECTION",
                    ImGuiDragDropFlags_AcceptBeforeDelivery
                        | ImGuiDragDropFlags_AcceptNoDrawDefaultRect);
                if (accepted != nullptr)
                {
                    if (accepted->IsDelivery())
                    {
                        m_pendingReparentTargetId = itemId;
                    }
                    ImGui::GetWindowDrawList()->AddRect(
                        nodeRectMin, nodeRectMax, u32(tokens().accent),
                        ImGui::GetStyle().FrameRounding, 0, dp(2.0f));
                }
            }
            ImGui::EndDragDropTarget();
        }
        g.LastItemData = savedItemData;

        if (nodeSelected
            && ImGui::BeginDragDropSource(ImGuiDragDropFlags_None))
        {
            m_pendingClickCollapseId = 0;
            if (!m_selectedIds.empty())
            {
                ImGui::SetDragDropPayload(
                    "EE_TREE_SELECTION", m_selectedIds.data(),
                    m_selectedIds.size() * sizeof(int));
            }
            char preview[256];
            if (ImGUIFonts::hasIcons())
            {
                std::snprintf(preview, sizeof(preview),
                              "%s  Move %zu item(s)",
                              uiIcon(UiIcon::ChangeParent),
                              m_selectedIds.size());
            }
            else
            {
                std::snprintf(preview, sizeof(preview),
                              "Move %zu item(s)", m_selectedIds.size());
            }
            ImGui::TextUnformatted(preview);
            ImGui::EndDragDropSource();
        }
        g.LastItemData = savedItemData;
    }

    // 步骤 5：绘制节点右键上下文菜单(悬停为灰色系)。
    if (!renaming && ImGui::BeginPopupContextItem("##HierarchyContext"))
    {
        const bool nameReadOnly = isNodeNameReadOnly(item);
        if (UI::menuItem("Rename", UiIcon::Rename, nullptr, false,
                         !nameReadOnly))
        {
            m_renamingNodeId = itemId;
            std::snprintf(m_renameBuffer, sizeof(m_renameBuffer), "%s",
                          item->getName().c_str());
            m_renameBuffer[sizeof(m_renameBuffer) - 1] = '\0';
            m_renameFocusPending = true;
        }
        const bool hoveredRename = ImGui::IsItemHovered(
            ImGuiHoveredFlags_AllowWhenDisabled);
        if (nameReadOnly && hoveredRename)
        {
            ImGui::SetTooltip("Name is read-only");
        }

        // Add Child 作为子菜单：悬停时在右侧展开类型选择对话框，
        // 鼠标移到其他菜单项时由 ImGui 自动收起子菜单。
        char addLabel[256];
        if (ImGUIFonts::hasIcons())
        {
            std::snprintf(addLabel, sizeof(addLabel), "%s   %s",
                          uiIcon(UiIcon::Add), "Add Child");
        }
        else
        {
            std::snprintf(addLabel, sizeof(addLabel), "%s", "Add Child");
        }
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                            ImVec2(dp(10.0f), dp(8.0f)));
        // ImGui 用 ItemInnerSpacing.x 作为子菜单与父菜单的水平重叠量，
        // 取负值使其变为间距，让类型选择对话框与右键菜单之间留出缝隙。
        const float innerSpacingY = ImGui::GetStyle().ItemInnerSpacing.y;
        ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing,
                            ImVec2(-dp(6.0f), innerSpacingY));
        const bool addMenuOpen = ImGui::BeginMenu(addLabel);
        ImGui::PopStyleVar();
        if (addMenuOpen)
        {
            if (drawAddPopup())
            {
                // 选中类型后关闭子菜单及父级右键菜单。
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndMenu();
        }
        ImGui::PopStyleVar();

        if (UI::menuItem("Delete", UiIcon::Delete))
        {
            requestDelete(PendingDelete::Selected);
        }
        const bool hoveredDelete = ImGui::IsItemHovered();
        if (UI::menuItem("Delete with sub items", UiIcon::DeleteSubTree))
        {
            requestDelete(PendingDelete::SelectionWithSubNodes);
        }
        const bool hoveredDeleteSub = ImGui::IsItemHovered();
        if (UI::menuItem("Change Parent", UiIcon::ChangeParent))
        {
            if (m_model != nullptr)
            {
                ENodePtr target = m_model->getLastSelection();
                if (target != nullptr)
                {
                    m_pendingReparentTargetId = target->getId();
                }
            }
        }
        const bool hoveredChangeParent = ImGui::IsItemHovered();
        if (hoveredChangeParent)
        {
            ImGui::SetTooltip("%s", kChangeParentTooltip);
        }
        if (UI::menuItem("Copy", UiIcon::Copy))
        {
            if (m_model != nullptr)
            {
                m_model->OnCopyNode();
            }
        }
        const bool hoveredCopy = ImGui::IsItemHovered();
        if (UI::menuItem("Copy Sub Tree", UiIcon::CopySubTree))
        {
            if (m_model != nullptr)
            {
                m_model->OnCopyWithSubNodes();
            }
        }
        const bool hoveredCopySub = ImGui::IsItemHovered();

        // 子菜单内控件(如搜索框)可能持有 ActiveId，导致 ImGui 自带的
        // "悬停到其他菜单项时收起子菜单" 逻辑失效；这里显式清理并收起子菜单。
        if (addMenuOpen && (hoveredDelete || hoveredDeleteSub
                            || hoveredChangeParent || hoveredCopy
                            || hoveredCopySub || hoveredRename))
        {
            ImGui::ClearActiveID();
            ImGuiContext* context = ImGui::GetCurrentContext();
            ImGui::ClosePopupToLevel(context->BeginPopupStack.Size, true);
        }

        ImGui::EndPopup();
    }

    // 步骤 6：如果节点已展开，递归绘制通过过滤条件的子节点。
    if (open && !leaf)
    {
        const size_t childCount = item->getChildCount();
        for (size_t i = 0; i < childCount; ++i)
        {
            ENodePtr child = item->getChild(static_cast<int>(i));
            if (child != nullptr && isVisible(child.get(), filter))
            {
                drawNode(child.get(), filter);
            }
        }
        ImGui::TreePop();
    }
    ImGui::PopID();
}

void ImGUITree::draw()
{
    // 重命名目标被外部删除时清理编辑状态。
    if (m_renamingNodeId != 0
        && (m_model == nullptr
            || m_model->getNodeById(m_renamingNodeId) == nullptr))
    {
        cancelRename();
    }

    // 步骤 1：创建 Tree 面板窗口(标题与 Windows 菜单名称保持一致)；
    // 窗口类去掉 tab 左侧菜单箭头。
    setPanelWindowClass();
    ImGui::Begin("Tree");

    // 步骤 2：绘制顶部对象操作按钮；点击 Add 在其下方弹出可添加类型菜单，
    // 默认挂到当前选中节点下(无选中时由 resolveAddParent 回退到根节点)。
    const ImVec2 addButtonPos = ImGui::GetCursorScreenPos();
    const bool addPopupOpen = ImGui::IsPopupOpen("##TreeAddPopup");
    if (UI::iconButton("##treeAdd", UiIcon::Add,
                       "Add Child (under selected)", addPopupOpen))
    {
        scheduleAddPopup(
            lastSelectedId(),
            ImVec2(addButtonPos.x,
                   addButtonPos.y + ImGui::GetFrameHeight()
                       + ImGUITheme::dp(2.0f)));
    }
    ImGui::SameLine();
    if (UI::iconButton("##treeDelete", UiIcon::Delete, "Delete"))
    {
        requestDelete(PendingDelete::Selected);
    }
    ImGui::SameLine();
    if (UI::iconButton("##treeChangeParent", UiIcon::ChangeParent,
                       kChangeParentTooltip))
    {
        if (m_model != nullptr)
        {
            ENodePtr target = m_model->getLastSelection();
            if (target != nullptr)
            {
                m_pendingReparentTargetId = target->getId();
            }
        }
    }
    ImGui::SameLine();
    if (UI::iconButton("##treeCopy", UiIcon::Copy, "Copy"))
    {
        if (m_model != nullptr)
        {
            m_model->OnCopyNode();
        }
    }
    ImGui::SameLine();
    if (UI::iconButton("##treeCopySub", UiIcon::CopySubTree, "Copy Sub Tree"))
    {
        if (m_model != nullptr)
        {
            m_model->OnCopyWithSubNodes();
        }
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
        ENodePtr root = m_model->getRoot();
        if (isVisible(root.get(), m_filter))
        {
            drawNode(root.get(), m_filter);
        }
    }
    ImGui::EndChild();

    // 处理拖放换父节点(延迟到树递归绘制结束后执行)。
    if (m_pendingReparentTargetId != 0)
    {
        const int targetId = m_pendingReparentTargetId;
        m_pendingReparentTargetId = 0;
        if (m_model != nullptr)
        {
            ENodePtr target = m_model->getNodeById(targetId);
            if (target != nullptr)
            {
                m_model->OnChangeParentOfSelectin(target);
                m_forceOpenId = targetId;
            }
        }
    }

    // 按在已选中节点上且未发生拖拽：鼠标释放后收敛为单选。
    if (m_pendingClickCollapseId != 0 && !ImGui::IsMouseDown(0)
        && !ImGui::IsDragDropActive())
    {
        const int collapseId = m_pendingClickCollapseId;
        m_pendingClickCollapseId = 0;
        if (m_model != nullptr && m_model->getNodeById(collapseId) != nullptr)
        {
            selectOnly(collapseId);
        }
    }

    // 统一处理延迟删除请求(工具栏/右键共用; 树递归绘制结束后执行, 避免悬垂节点)。
    processPendingDelete();

    // 步骤 6：处理延迟打开的 Add 弹出菜单(顶部按钮与右键菜单共用同一 picker)。
    if (m_pendingAddPopupOpen)
    {
        m_pendingAddPopupOpen = false;
        ImGui::OpenPopup("##TreeAddPopup");
    }
    if (ImGui::IsPopupOpen("##TreeAddPopup"))
    {
        ImGui::SetNextWindowPos(m_addPopupPos);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                            ImVec2(dp(10.0f), dp(8.0f)));
        if (ImGui::BeginPopup("##TreeAddPopup"))
        {
            if (drawAddPopup())
            {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
        ImGui::PopStyleVar();
    }

    // 步骤 7：关闭面板窗口。
    ImGui::End();
}

} // namespace PluginUIImgui
