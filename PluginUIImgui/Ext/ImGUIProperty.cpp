// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "ImGUIProperty.h"

#include "ImGUIFonts.h"
#include "ImGUIPanelWindow.h"
#include "ImGUITheme.h"
#include "ImGUIWidgets.h"

#include <Document/EManager.h>
#include <FileInfo/EFileDialog.h>
#include <Node/ENode.h>

#include "imgui.h"

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cmath>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace PluginUIImgui
{

namespace
{

using namespace ImGUITheme;

// 下拉/弹出列表项配色：选中项蓝色(悬停保持蓝色)，非选中项悬停为灰色系。
void pushSelectableItemColors(bool itemSelected)
{
    ImGui::PushStyleColor(ImGuiCol_Header, tokens().selection);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered,
        itemSelected ? tokens().selectionHover : tokens().buttonHover);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive,
        itemSelected ? tokens().selectionHover : tokens().buttonHover);
}

void popSelectableItemColors()
{
    ImGui::PopStyleColor(3);
}

// 当前分组表格的屏幕左边界与整表宽度（供需要跨列独占一行的属性使用）。
float g_groupTableLeft = 0.0f;
float g_groupTableWidth = 0.0f;
// 表格行分隔线补丁：隐藏指定行顶边线 / 追加指定 y 的分隔线(函数子控件用)。
std::vector<float> g_hiddenRowBorders;
std::vector<float> g_extraRowBorders;

// 紧凑表格：FramePadding 降至 3px，CellPadding 4x2，约 23px 行高。
void pushTableStyle()
{
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding,
                        ImVec2(dp(4.0f), dp(2.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(ImGui::GetStyle().FramePadding.x, dp(3.0f)));
}

bool beginGroupTable(const char* id)
{
    g_groupTableLeft = ImGui::GetCursorScreenPos().x;
    g_groupTableWidth = ImGui::GetContentRegionAvail().x;
    g_hiddenRowBorders.clear();
    g_extraRowBorders.clear();
    pushTableStyle();
    const ImGuiTableFlags flags =
        ImGuiTableFlags_SizingStretchProp
        | ImGuiTableFlags_BordersInnerH
        | ImGuiTableFlags_NoPadOuterX
        | ImGuiTableFlags_NoClip; // 允许矩阵三行跨两列绘制
    if (!ImGui::BeginTable(id, 2, flags))
    {
        ImGui::PopStyleVar(2);
        return false;
    }
    ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.42f);
    ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.58f);
    return true;
}

void endGroupTable()
{
    ImGui::EndTable();
    if (!g_hiddenRowBorders.empty() || !g_extraRowBorders.empty())
    {
        ImDrawList* drawList = ImGui::GetWindowDrawList();
        const float left = g_groupTableLeft;
        const float right = g_groupTableLeft + g_groupTableWidth;
        for (float y : g_hiddenRowBorders)
        {
            drawList->AddRectFilled(
                ImVec2(left, y - dp(1.0f)), ImVec2(right, y + dp(2.0f)),
                u32(tokens().panelAlt));
        }
        for (float y : g_extraRowBorders)
        {
            // vsgImGui 内置 ImGui 1.92.9 的 AddLineH 无 flags 参数。
            drawList->AddLineH(left, right, y, u32(tokens().border),
                               dp(1.0f));
        }
        g_hiddenRowBorders.clear();
        g_extraRowBorders.clear();
    }
    ImGui::PopStyleVar(2);
}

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

bool propertyTypeIcon(const ENodeMetaPropertyPtr& prop, UiIcon& icon)
{
    const EString& typeName = prop->typeName;
    if (typeName == "int")
    {
        icon = prop->ifEnum ? UiIcon::TypeEnum : UiIcon::TypeInt;
        return true;
    }
    if (typeName == "long")
    {
        icon = UiIcon::TypeInt;
        return true;
    }
    if (typeName == "double")
    {
        icon = UiIcon::TypeDouble;
        return true;
    }
    if (typeName == "bool")
    {
        icon = UiIcon::TypeBool;
        return true;
    }
    if (typeName == "EString")
    {
        icon = UiIcon::TypeString;
        return true;
    }
    if (typeName == "EFileInfo")
    {
        icon = UiIcon::Folder;
        return true;
    }
    if (typeName == "EVec2")
    {
        icon = UiIcon::TypeVec2;
        return true;
    }
    if (typeName == "EVec3")
    {
        icon = UiIcon::TypeVec3;
        return true;
    }
    if (typeName == "EVec4")
    {
        icon = UiIcon::TypeVec4;
        return true;
    }
    if (typeName == "EColor")
    {
        icon = UiIcon::TypeColor;
        return true;
    }
    if (typeName == "EMatrix4x4")
    {
        icon = UiIcon::TypeMatrix;
        return true;
    }
    if (typeName == "Variant")
    {
        icon = UiIcon::TypeVariant;
        return true;
    }
    if (typeName == "EIntList")
    {
        icon = UiIcon::TypeIntList;
        return true;
    }
    if (typeName == "EDoubleList")
    {
        icon = UiIcon::TypeDoubleList;
        return true;
    }
    if (typeName == "EStringList")
    {
        icon = UiIcon::TypeStringList;
        return true;
    }
    if (typeName == "EBoolList")
    {
        icon = UiIcon::TypeBoolList;
        return true;
    }
    if (typeName == "ENodeRef")
    {
        icon = UiIcon::TypeRef;
        return true;
    }
    if (typeName == "ENodePtr")
    {
        icon = UiIcon::TypeRef;
        return true;
    }
    return false;
}

void ensureFunctionParamDefault(const ENodeMetaPropertyPtr& prop)
{
    if (prop == nullptr || prop->value.m_type != EVariant::EMPTY)
    {
        return;
    }
    const EString& typeName = prop->typeName;
    if (typeName == "int")
    {
        prop->value = EVariant(0);
    }
    else if (typeName == "long")
    {
        prop->value = EVariant(static_cast<long>(0));
    }
    else if (typeName == "double")
    {
        prop->value = EVariant(0.0);
    }
    else if (typeName == "bool")
    {
        prop->value = EVariant(false);
    }
    else if (typeName == "EString")
    {
        prop->value = EVariant(EString());
    }
    else if (typeName == "EFileInfo")
    {
        prop->value = EVariant(EFileInfo(EString()));
    }
    else if (typeName == "EVec2")
    {
        prop->value = EVariant(EVec2());
    }
    else if (typeName == "EVec3")
    {
        prop->value = EVariant(EVec3());
    }
    else if (typeName == "EVec4")
    {
        prop->value = EVariant(EVec4());
    }
    else if (typeName == "EColor")
    {
        prop->value = EVariant(EColor());
    }
    else if (typeName == "EMatrix4x4")
    {
        prop->value = EVariant(EMatrix4x4());
    }
    else if (typeName == "Variant")
    {
        prop->value = EVariant();
    }
    else if (typeName == "EIntList")
    {
        prop->value = EVariant(EIntList());
    }
    else if (typeName == "EDoubleList")
    {
        prop->value = EVariant(EDoubleList());
    }
    else if (typeName == "EStringList")
    {
        prop->value = EVariant(EStringList());
    }
    else if (typeName == "EBoolList")
    {
        prop->value = EVariant(EBoolList());
    }
    else if (typeName == "ENodeRef")
    {
        prop->value = EVariant(ENodeRef());
    }
    else if (typeName == "ENodePtr")
    {
        prop->value = EVariant(ENodePtr());
    }
#ifdef _WIN32
    else if (typeName == "intptr_t")
    {
        prop->value = EVariant(static_cast<intptr_t>(0));
    }
#endif
}

// 数值输入框 + 步进按钮：+ 在左、- 在右（与 ImGui 默认顺序相反）。
// 按钮与 InputScalar 内置按钮尺寸/间距一致，支持长按连发与 Ctrl+单击快速步进。
bool inputIntWithPlusMinus(const char* label, int* value,
                           int step, int stepFast)
{
    const ImGuiStyle& style = ImGui::GetStyle();
    const float buttonSize = ImGui::GetFrameHeight();
    const float spacing = style.ItemInnerSpacing.x;
    const float totalWidth = ImGui::CalcItemWidth();

    ImGui::PushID(label);
    ImGui::SetNextItemWidth(std::max(
        1.0f, totalWidth - (buttonSize + spacing) * 2.0f));
    bool changed = ImGui::InputInt("##input", value, 0, 0);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(style.FramePadding.y, style.FramePadding.y));
    ImGui::PushItemFlag(ImGuiItemFlags_ButtonRepeat, true);
    ImGui::SameLine(0.0f, spacing);
    if (ImGui::Button("+", ImVec2(buttonSize, buttonSize)))
    {
        *value += ImGui::GetIO().KeyCtrl ? stepFast : step;
        changed = true;
    }
    ImGui::SameLine(0.0f, spacing);
    if (ImGui::Button("-", ImVec2(buttonSize, buttonSize)))
    {
        *value -= ImGui::GetIO().KeyCtrl ? stepFast : step;
        changed = true;
    }
    ImGui::PopItemFlag();
    ImGui::PopStyleVar();
    ImGui::PopID();
    return changed;
}

bool inputDoubleWithPlusMinus(const char* label, double* value,
                              double step, double stepFast,
                              const char* format)
{
    const ImGuiStyle& style = ImGui::GetStyle();
    const float buttonSize = ImGui::GetFrameHeight();
    const float spacing = style.ItemInnerSpacing.x;
    const float totalWidth = ImGui::CalcItemWidth();

    ImGui::PushID(label);
    ImGui::SetNextItemWidth(std::max(
        1.0f, totalWidth - (buttonSize + spacing) * 2.0f));
    bool changed = ImGui::InputDouble("##input", value, 0.0, 0.0, format);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(style.FramePadding.y, style.FramePadding.y));
    ImGui::PushItemFlag(ImGuiItemFlags_ButtonRepeat, true);
    ImGui::SameLine(0.0f, spacing);
    if (ImGui::Button("+", ImVec2(buttonSize, buttonSize)))
    {
        *value += ImGui::GetIO().KeyCtrl ? stepFast : step;
        changed = true;
    }
    ImGui::SameLine(0.0f, spacing);
    if (ImGui::Button("-", ImVec2(buttonSize, buttonSize)))
    {
        *value -= ImGui::GetIO().KeyCtrl ? stepFast : step;
        changed = true;
    }
    ImGui::PopItemFlag();
    ImGui::PopStyleVar();
    ImGui::PopID();
    return changed;
}

void drawDashedLine(ImDrawList* drawList, const ImVec2& a, const ImVec2& b,
                    ImU32 color, float thickness,
                    float dashLength, float gapLength)
{
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    const float total = std::sqrt(dx * dx + dy * dy);
    if (total < 1e-3f)
    {
        return;
    }
    const ImVec2 dir(dx / total, dy / total);
    for (float t = 0.0f; t < total; t += dashLength + gapLength)
    {
        const float end = std::min(t + dashLength, total);
        drawList->AddLine(
            ImVec2(a.x + dir.x * t, a.y + dir.y * t),
            ImVec2(a.x + dir.x * end, a.y + dir.y * end),
            color, thickness);
    }
}

void drawAxisDouble(const char* id, const char* axisLabel,
                    const ImVec4& axisColor, double* value, bool& changed,
                    bool withSteps = false, float inputWidth = 0.0f,
                    bool draggableLabel = false)
{
    ImGui::PushID(id);
    bool drawDragIndicator = false;
    ImVec2 dragStart(0.0f, 0.0f);
    ImVec2 dragEnd(0.0f, 0.0f);
    if (draggableLabel)
    {
        // 轴字母作为拖动把手：按住上下拖动改值（上拖增大、下拖减小）。
        const ImVec2 labelSize = ImGui::CalcTextSize(axisLabel);
        const float frameHeight = ImGui::GetFrameHeight();
        const float labelWidth = labelSize.x + dp(6.0f);
        const ImVec2 pos = ImGui::GetCursorScreenPos();
        ImGui::InvisibleButton("##axisDrag", ImVec2(labelWidth, frameHeight));
        const bool hovered = ImGui::IsItemHovered();
        const bool active = ImGui::IsItemActive();
        ImDrawList* drawList = ImGui::GetWindowDrawList();
        if (hovered || active)
        {
            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNS);
            drawList->AddRectFilled(
                pos, ImVec2(pos.x + labelWidth, pos.y + frameHeight),
                u32(tokens().rowHover), dp(3.0f));
        }
        drawList->AddText(
            ImVec2(pos.x + (labelWidth - labelSize.x) * 0.5f,
                   pos.y + (frameHeight - labelSize.y) * 0.5f),
            u32(axisColor), axisLabel);
        dragStart = ImVec2(pos.x + labelWidth * 0.5f,
                           pos.y + frameHeight * 0.5f);
        if (active)
        {
            drawDragIndicator = true;
            dragEnd = ImGui::GetIO().MousePos;
            const ImGuiIO& io = ImGui::GetIO();
            if (io.MouseDelta.y != 0.0f)
            {
                // 依据鼠标 Y 方向位移累计改值；Shift 微调(×0.1)，Ctrl 加速(×10)。
                double speed = 0.1;
                if (io.KeyShift)
                {
                    speed *= 0.1;
                }
                if (io.KeyCtrl)
                {
                    speed *= 10.0;
                }
                *value += -static_cast<double>(io.MouseDelta.y) * speed;
                changed = true;
            }
        }
    }
    else
    {
        ImGui::PushStyleColor(ImGuiCol_Text, axisColor);
        ImGui::TextUnformatted(axisLabel);
        ImGui::PopStyleColor();
    }
    ImGui::SameLine(0.0f, dp(4.0f));
    ImGui::SetNextItemWidth(inputWidth > 0.0f ? inputWidth : -FLT_MIN);
    if (withSteps)
    {
        // + 在左、- 在右（±0.1，Ctrl+单击 ±1.0）。
        if (inputDoubleWithPlusMinus("##value", value, 0.1, 1.0, "%.4f"))
        {
            changed = true;
        }
    }
    else if (ImGui::InputDouble("##value", value, 0.0, 0.0, "%.4f"))
    {
        changed = true;
    }
    if (drawDragIndicator)
    {
        // 拖动时用前景虚线连接轴字母与鼠标位置（使用对应轴色）。
        drawDashedLine(ImGui::GetForegroundDrawList(), dragStart, dragEnd,
                       u32(withAlpha(axisColor, 0.95f)), dp(1.5f),
                       dp(5.0f), dp(4.0f));
    }
    ImGui::PopID();
}

void copyToBuffer(const EString& text, char* buffer, size_t size)
{
    const size_t len = text.size() < size - 1 ? text.size() : size - 1;
    std::memcpy(buffer, text.c_str(), len);
    buffer[len] = '\0';
}

void collectModelNodes(const ENodePtr& item, std::vector<ENodePtr>& out)
{
    if (item == nullptr)
    {
        return;
    }
    out.push_back(item);
    for (size_t i = 0; i < item->getChildCount(); ++i)
    {
        collectModelNodes(item->getChild(static_cast<int>(i)), out);
    }
}

struct ListDragState
{
    const void* owner = nullptr;
    int from = -1;
};

ListDragState g_listDrag;

/**列表行首拖拽把手：按住上下拖动可调整列表顺序。当前行的垂直范围记入 ranges。*/
void listDragHandle(const void* owner, int index,
                    const ImVec2& rowStart, float rowHeight,
                    std::vector<ImVec2>& ranges)
{
    const float handleWidth = dp(14.0f);
    ImGui::PushID("##listDrag");
    ImGui::InvisibleButton("##grip", ImVec2(handleWidth, rowHeight));
    const bool hovered = ImGui::IsItemHovered();
    const bool active = ImGui::IsItemActive();
    if (ImGui::IsItemActivated())
    {
        g_listDrag.owner = owner;
        g_listDrag.from = index;
    }
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    if (hovered || active)
    {
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
        drawList->AddRectFilled(
            rowStart,
            ImVec2(rowStart.x + handleWidth, rowStart.y + rowHeight),
            u32(tokens().rowHover), dp(2.0f));
    }
    // 两列三行圆点 grip 图标。
    const ImU32 dotColor = u32((hovered || active)
        ? tokens().text : tokens().textSecondary);
    const float cx = rowStart.x + handleWidth * 0.5f;
    const float cy = rowStart.y + rowHeight * 0.5f;
    for (int row = -1; row <= 1; ++row)
    {
        const float py = cy + dp(3.0f) * static_cast<float>(row);
        drawList->AddCircleFilled(ImVec2(cx - dp(1.6f), py), dp(1.0f), dotColor);
        drawList->AddCircleFilled(ImVec2(cx + dp(1.6f), py), dp(1.0f), dotColor);
    }
    ImGui::PopID();
    ranges.emplace_back(rowStart.y, rowStart.y + rowHeight);
}

/**列表拖拽收尾：绘制插入指示线；松开鼠标时输出 from/to（to != from 表示需要移动）。*/
bool finishListDragReorder(const void* owner, int count,
                           const std::vector<ImVec2>& ranges,
                           const ImVec2& listOrigin, float listWidth,
                           int& outFrom, int& outTo)
{
    outFrom = -1;
    outTo = -1;
    if (g_listDrag.owner != owner || g_listDrag.from < 0)
    {
        return false;
    }
    if (g_listDrag.from >= count || ranges.empty())
    {
        g_listDrag = ListDragState();
        return false;
    }
    const float mouseY = ImGui::GetIO().MousePos.y;
    int slot = count;
    for (int i = 0; i < count && i < static_cast<int>(ranges.size()); ++i)
    {
        const float center = (ranges[i].x + ranges[i].y) * 0.5f;
        if (mouseY < center)
        {
            slot = i;
            break;
        }
    }
    float lineY = 0.0f;
    if (slot <= 0)
    {
        lineY = ranges[0].x - dp(2.0f);
    }
    else if (slot >= count)
    {
        lineY = ranges.back().y + dp(2.0f);
    }
    else
    {
        lineY = (ranges[slot - 1].y + ranges[slot].x) * 0.5f;
    }
    if (ImGui::IsMouseDown(ImGuiMouseButton_Left))
    {
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
        ImGui::GetForegroundDrawList()->AddRectFilled(
            ImVec2(listOrigin.x, lineY - dp(1.0f)),
            ImVec2(listOrigin.x + listWidth, lineY + dp(1.0f)),
            u32(tokens().accent), dp(1.0f));
        return false;
    }
    const int from = g_listDrag.from;
    int to = (slot > from) ? slot - 1 : slot;
    g_listDrag = ListDragState();
    if (to < 0)
    {
        to = 0;
    }
    if (to >= count)
    {
        to = count - 1;
    }
    outFrom = from;
    outTo = to;
    return to != from;
}

} // namespace

ImGUIProperty::~ImGUIProperty() = default;

void ImGUIProperty::setModel(const EModelPtr& model)
{
    m_model = model;
}

void ImGUIProperty::saveNodeViewState(const ENodePtr& node)
{
    if (node == nullptr)
    {
        return;
    }
    NodeViewState& state = m_nodeViewStates[node->getId()];
    state.scrollY = m_lastScrollY;
    state.groupExpanded.clear();
    for (const auto& entry : m_groupStates)
    {
        state.groupExpanded[entry.first] = entry.second.open;
    }
}

void ImGUIProperty::restoreNodeViewState(const ENodePtr& node)
{
    // 当前显示节点的分组动画状态随节点切换重置; 有保存记录时按记录恢复展开状态。
    m_groupStates.clear();
    m_pendingRestoreScrollY = -1.0f;
    if (node == nullptr)
    {
        return;
    }
    const auto it = m_nodeViewStates.find(node->getId());
    if (it == m_nodeViewStates.end())
    {
        return;
    }
    const NodeViewState& state = it->second;
    for (const auto& entry : state.groupExpanded)
    {
        GroupAnimState& anim = m_groupStates[entry.first];
        anim.open = entry.second;
        anim.openness = entry.second ? 1.0f : 0.0f;
        anim.contentHeight = 0.0f;
    }
    m_pendingRestoreScrollY = state.scrollY;
}

void ImGUIProperty::draw()
{
    // 步骤 0：从模型获取最后选中的对象; 切换节点前保存旧节点的浏览状态,
    // 切换后恢复新节点的分组展开状态与滚动位置。
    ENodePtr selectedNode;
    if (m_model != nullptr)
    {
        selectedNode = m_model->getLastSelection();
    }
    if (selectedNode != m_currentNode)
    {
        saveNodeViewState(m_currentNode);
        m_currentNode = selectedNode;
        restoreNodeViewState(m_currentNode);
    }

    // 步骤 1：创建 Property 面板窗口(标题与 Windows 菜单名称保持一致)；
    // 窗口类去掉 tab 左侧菜单箭头。
    setPanelWindowClass();
    ImGui::Begin("Property");
    if (m_pendingRestoreScrollY >= 0.0f)
    {
        // ImGui 在下一帧 Begin 时应用该滚动目标(使用新节点本帧提交的内容高度钳制)。
        ImGui::SetScrollY(m_pendingRestoreScrollY);
        m_pendingRestoreScrollY = -1.0f;
    }
    drawNodeBody(m_currentNode);
    // 记录本帧滚动位置, 供下次切换前保存。
    m_lastScrollY = ImGui::GetScrollY();
    ImGui::End();
}

void ImGUIProperty::drawNodeBody(const ENodePtr& node)
{
    UI::searchField("##PropertySearch", m_search,
                    IM_ARRAYSIZE(m_search), "Search properties...");
    ImGui::Spacing();

    if (node == nullptr)
    {
        ImGui::TextDisabled("No selection");
        return;
    }

    // 步骤 2：从当前 item 的 meta 获取属性与函数，统一刷新属性快照。
    ENodeMetaPtr meta = node->getOrCreatMeta();
    if (meta == nullptr)
    {
        ImGui::TextDisabled("No meta");
        return;
    }

    for (size_t i = 0; i < meta->getPropertyCount(); ++i)
    {
        ENodeMetaPropertyPtr prop = meta->getProperty(static_cast<int>(i));
        if (prop != nullptr)
        {
            prop->getPropertyValue(prop->value);
        }
    }

    // 属性组可见性：当前项及其祖先链上被隐藏的组不显示。
    auto groupVisible = [this, &node](const EString& group) -> bool
    {
        ENode* item = node.get();
        while (item != nullptr)
        {
            ENodeMetaPtr itemMeta = item->getOrCreatMeta();
            if (itemMeta != nullptr && !itemMeta->isPropertyGroupVisible(group))
            {
                return false;
            }
            item = item->getParentCount() > 0 ? item->getParent(0) : nullptr;
        }
        return true;
    };

    // 步骤 3：按声明顺序收集分组(属性与函数交叉排列)。
    struct GroupMember
    {
        int index = 0;
        bool ifFunction = false;
        ENodeMetaFunctionPtr fun;
        ENodeMetaPropertyPtr prop;
    };
    struct GroupInfo
    {
        EString name;
        int minRegOrder = INT_MAX;
        std::vector<GroupMember> members;
    };
    std::map<EString, GroupInfo> groupMap;
    auto getGroup = [&groupMap](const EString& name) -> GroupInfo&
    {
        auto it = groupMap.find(name);
        if (it == groupMap.end())
        {
            GroupInfo info;
            info.name = name;
            it = groupMap.emplace(name, std::move(info)).first;
        }
        return it->second;
    };

    for (size_t i = 0; i < meta->getFunctionCount(); ++i)
    {
        ENodeMetaFunctionPtr fun = meta->getFunction(static_cast<int>(i));
        if (fun == nullptr
            || fun->getFunType() == ENodeMetaFunction::CONSTRUCTOR)
        {
            continue;
        }
        const EString groupName = fun->getGroupName().empty()
            ? meta->getClassName() : fun->getGroupName();
        if (!groupVisible(groupName)
            || (!containsIgnoreCase(fun->getName(), m_search)
                && !containsIgnoreCase(fun->nameCN, m_search)))
        {
            continue;
        }
        GroupInfo& group = getGroup(groupName);
        group.minRegOrder = std::min(group.minRegOrder, fun->getRegOrder());
        GroupMember member;
        member.index = fun->getIndex();
        member.ifFunction = true;
        member.fun = fun;
        group.members.push_back(member);
    }

    for (size_t i = 0; i < meta->getPropertyCount(); ++i)
    {
        ENodeMetaPropertyPtr prop = meta->getProperty(static_cast<int>(i));
        if (prop == nullptr || !prop->ifShowUI)
        {
            continue;
        }
        const EString groupName = prop->groupName.empty()
            ? meta->getClassName() : prop->groupName;
        if (!groupVisible(groupName)
            || (!containsIgnoreCase(prop->name, m_search)
                && !containsIgnoreCase(prop->nameCN, m_search)))
        {
            continue;
        }
        GroupInfo& group = getGroup(groupName);
        group.minRegOrder = std::min(group.minRegOrder, prop->regOrder);
        GroupMember member;
        member.index = prop->index;
        member.ifFunction = false;
        member.prop = prop;
        group.members.push_back(member);
    }

    auto rank = [](int index) { return index <= 0 ? INT_MAX : index; };
    std::vector<GroupInfo*> orderedGroups;
    for (auto& entry : groupMap)
    {
        GroupInfo& group = entry.second;
        std::stable_sort(group.members.begin(), group.members.end(),
                         [&rank](const GroupMember& a, const GroupMember& b)
                         {
                             return rank(a.index) < rank(b.index);
                         });
        orderedGroups.push_back(&group);
    }
    std::stable_sort(orderedGroups.begin(), orderedGroups.end(),
                     [](const GroupInfo* a, const GroupInfo* b)
                     {
                         return a->minRegOrder < b->minRegOrder;
                     });

    // 步骤 4：逐组绘制属性表(组标题带折叠/展开动画)。
    const float deltaTime = ImGui::GetIO().DeltaTime;
    for (GroupInfo* group : orderedGroups)
    {
        ImGui::PushID(group->name.c_str());

        GroupAnimState& anim = m_groupStates[group->name];
        if (anim.open)
        {
            anim.openness = std::min(1.0f, anim.openness + deltaTime * 14.0f);
        }
        else
        {
            anim.openness = std::max(0.0f, anim.openness - deltaTime * 14.0f);
        }

        // 4.1 绘制可点击的组标题栏(通栏圆角背景 + 箭头 + 图标 + 文本)。
        const ImVec2 headerPos = ImGui::GetCursorScreenPos();
        const float headerWidth = ImGui::GetContentRegionAvail().x;
        const float headerHeight = ImGui::GetFrameHeight();
        ImGui::InvisibleButton("##groupHeader", ImVec2(headerWidth, headerHeight));
        const bool headerClicked = ImGui::IsItemClicked();
        const bool headerHovered = ImGui::IsItemHovered();
        if (headerClicked)
        {
            anim.open = !anim.open;
        }

        ImDrawList* headerDrawList = ImGui::GetWindowDrawList();
        headerDrawList->AddRectFilled(
            headerPos,
            ImVec2(headerPos.x + headerWidth, headerPos.y + headerHeight),
            u32(headerHovered ? tokens().rowHover : tokens().chrome),
            dp(3.0f));

        ImFont* iconFont = ImGUIFonts::treeFont();
        if (iconFont == nullptr)
        {
            iconFont = ImGui::GetFont();
        }
        const float fontSize = ImGui::GetFontSize();
        const float textY = headerPos.y
            + (headerHeight - ImGui::CalcTextSize(group->name.c_str()).y) * 0.5f;
        float textX = headerPos.x + dp(6.0f);
        const char* chevron = uiIcon(anim.openness > 0.5f
            ? UiIcon::ChevronDown : UiIcon::ChevronRight);
        headerDrawList->AddText(iconFont, fontSize, ImVec2(textX, textY),
                                u32(tokens().text), chevron);
        textX += ImGui::CalcTextSize(chevron).x + dp(6.0f);
        const char* groupIcon = uiIcon(UiIcon::Settings);
        headerDrawList->AddText(iconFont, fontSize, ImVec2(textX, textY),
                                u32(tokens().text), groupIcon);
        textX += ImGui::CalcTextSize(groupIcon).x + dp(6.0f);
        headerDrawList->AddText(ImVec2(textX, textY),
                                u32(tokens().text), group->name.c_str());

        ImGui::Dummy(ImVec2(headerWidth, dp(2.0f)));

        // 4.2 组内容：完全展开时直接绘制并记录高度；动画过程中用子区域裁剪高度。
        if (anim.openness >= 0.999f)
        {
            const float startY = ImGui::GetCursorPosY();
            if (beginGroupTable("##GroupTable"))
            {
                for (const GroupMember& member : group->members)
                {
                    if (member.ifFunction)
                    {
                        drawFunctionRow(member.fun);
                    }
                    else
                    {
                        drawPropertyRow(member.prop);
                    }
                }
                endGroupTable();
            }
            anim.contentHeight = ImGui::GetCursorPosY() - startY;
        }
        else if (anim.openness > 0.001f && anim.contentHeight > 0.0f)
        {
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
            const float clipHeight =
                std::max(dp(1.0f), anim.contentHeight * anim.openness);
            const ImGuiWindowFlags childFlags =
                ImGuiWindowFlags_NoScrollbar
                | ImGuiWindowFlags_NoScrollWithMouse
                | ImGuiWindowFlags_NoBackground;
            if (ImGui::BeginChild("##groupContent", ImVec2(0.0f, clipHeight),
                                  ImGuiChildFlags_None, childFlags))
            {
                if (beginGroupTable("##GroupTable"))
                {
                    for (const GroupMember& member : group->members)
                    {
                        if (member.ifFunction)
                        {
                            drawFunctionRow(member.fun);
                        }
                        else
                        {
                            drawPropertyRow(member.prop);
                        }
                    }
                    endGroupTable();
                }
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();
        }
        ImGui::PopID();
    }

}

void ImGUIProperty::drawPropertyRow(const ENodeMetaPropertyPtr& prop)
{
    if (prop == nullptr)
    {
        return;
    }

    ImGui::PushID(prop->name.c_str());
    ImGui::TableNextRow();
    ImGui::TableNextColumn();

    EString tooltip = "Type: " + prop->typeName;
    if (!prop->descriptionEN.empty())
    {
        tooltip += "\n" + prop->descriptionEN;
    }
    else if (!prop->description.empty())
    {
        tooltip += "\n" + prop->description;
    }
    // 属性显示名去掉 "ui_" 前缀（底层属性名保持不变）。
    EString displayName = prop->name;
    if (displayName.rfind("ui_", 0) == 0)
    {
        displayName = displayName.substr(3);
    }
    UiIcon typeIcon = UiIcon::Info;
    if (propertyTypeIcon(prop, typeIcon))
    {
        UI::rowLabel(displayName.c_str(), tooltip.c_str(), prop->ifReadOnly,
                     typeIcon);
    }
    else
    {
        UI::rowLabel(displayName.c_str(), tooltip.c_str(), prop->ifReadOnly);
    }

    ImGui::TableNextColumn();
    if (prop->typeName == "EMatrix4x4")
    {
        // 首行最右端：Local / World 参考系下拉框。
        EMatrix4x4 matrixValue = prop->value.m_type == EVariant::MATRIX_4X4
            ? prop->value.to_EMatrix4x4() : EMatrix4x4();
        int frameIndex = (matrixValue.frame == EMatrix4x4::WORLD) ? 1 : 0;
        if (prop->ifReadOnly)
        {
            ImGui::BeginDisabled();
        }
        ImGui::SetNextItemWidth(-FLT_MIN);
        if (ImGui::BeginCombo("##matrixFrame",
                              frameIndex == 1 ? "World" : "Local"))
        {
            const char* frameLabels[2] = {"Local", "World"};
            for (int i = 0; i < 2; ++i)
            {
                const bool itemSelected = (i == frameIndex);
                ImGui::PushID(i);
                // 与树节点/枚举下拉一致：选中项蓝色，悬停项灰色系。
                pushSelectableItemColors(itemSelected);
                const bool clicked = ImGui::Selectable(frameLabels[i], itemSelected);
                popSelectableItemColors();
                if (clicked && !itemSelected)
                {
                    EMatrix4x4 updated = matrixValue;
                    updated.frame = (i == 1)
                        ? EMatrix4x4::WORLD : EMatrix4x4::LOCAL;
                    prop->setPropertyValueAndNotify(EVariant(updated));
                }
                if (itemSelected)
                {
                    ImGui::SetItemDefaultFocus();
                }
                ImGui::PopID();
            }
            ImGui::EndCombo();
        }
        if (prop->ifReadOnly)
        {
            ImGui::EndDisabled();
        }

        // 矩阵：Position/Rotation/Scale 三行并排布局，沿用当前表格行跨两列续画，
        // 不再另起一行，避免 Matrix 标题行下方多出表格横线。
        const float bodyY = ImGui::GetCursorScreenPos().y;
        ImGui::SetCursorScreenPos(ImVec2(
            g_groupTableLeft + ImGui::GetStyle().CellPadding.x, bodyY));
        drawPropertyValue(prop);
    }
    else
    {
        drawPropertyValue(prop);
    }
    ImGui::PopID();
}

void ImGUIProperty::drawFunctionRow(const ENodeMetaFunctionPtr& fun)
{
    if (fun == nullptr)
    {
        return;
    }

    ImGui::PushID(fun->getName().c_str());
    ImGui::TableNextRow();
    ImGui::TableNextColumn();

    EString tooltip = fun->descriptionEN.empty()
        ? fun->description : fun->descriptionEN;
    // 函数显示名同样去掉 "ui_" 前缀（底层函数名保持不变）。
    EString displayName = fun->getName();
    if (displayName.rfind("ui_", 0) == 0)
    {
        displayName = displayName.substr(3);
    }
    UI::rowLabel(displayName.c_str(),
                 tooltip.empty() ? nullptr : tooltip.c_str(), false,
                 UiIcon::TypeFunction);

    ImGui::TableNextColumn();
    const size_t paramCount = fun->getPropertyCount();
    const bool callable = paramCount <= 5;
    if (!callable)
    {
        ImGui::BeginDisabled();
    }
    if (UI::iconTextButton("##call", UiIcon::Select, "Call"))
    {
        std::vector<EVariant> argumentValues;
        std::vector<EVariant*> argumentPtrs;
        argumentValues.reserve(paramCount);
        argumentPtrs.reserve(paramCount);
        for (size_t i = 0; i < paramCount; ++i)
        {
            ENodeMetaPropertyPtr param = fun->getProperty(static_cast<int>(i));
            ensureFunctionParamDefault(param);
            argumentValues.push_back(
                param != nullptr ? param->value : EVariant());
            argumentPtrs.push_back(&argumentValues.back());
        }
        EVariant result;
        fun->call(&result, argumentPtrs);
        ENodeMetaPropertyPtr returnProp = fun->getReturnProperty();
        if (returnProp != nullptr)
        {
            returnProp->setPropertyValue(result);
        }
    }
    if (!callable)
    {
        ImGui::EndDisabled();
        ImGui::SetItemTooltip(
            "Functions with more than 5 parameters are not supported yet");
    }

    // 参数子控件：缩进显示在函数行下方，复用属性编辑控件。
    for (size_t i = 0; i < paramCount; ++i)
    {
        ENodeMetaPropertyPtr param = fun->getProperty(static_cast<int>(i));
        if (param == nullptr)
        {
            continue;
        }
        ensureFunctionParamDefault(param);
        ImGui::PushID(static_cast<int>(i));
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        g_hiddenRowBorders.push_back(
            ImGui::GetCursorScreenPos().y - ImGui::GetStyle().CellPadding.y);
        ImGui::Indent(dp(14.0f));
        EString paramTooltip = "Type: " + param->typeName;
        UiIcon paramIcon = UiIcon::Info;
        if (propertyTypeIcon(param, paramIcon))
        {
            UI::rowLabel(param->name.c_str(), paramTooltip.c_str(), false,
                         paramIcon);
        }
        else
        {
            UI::rowLabel(param->name.c_str(), paramTooltip.c_str(), false);
        }
        ImGui::Unindent(dp(14.0f));
        ImGui::TableNextColumn();
        drawPropertyValue(param);
        ImGui::PopID();
    }

    // 返回值子控件：只读显示调用结果(返回类型为 void 时不显示)。
    ENodeMetaPropertyPtr returnProp = fun->getReturnProperty();
    if (returnProp != nullptr && !returnProp->typeName.empty()
        && returnProp->typeName != "void")
    {
        ImGui::PushID("##return");
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        g_hiddenRowBorders.push_back(
            ImGui::GetCursorScreenPos().y - ImGui::GetStyle().CellPadding.y);
        ImGui::Indent(dp(14.0f));
        EString returnTooltip = "Return type: " + returnProp->typeName;
        UiIcon returnIcon = UiIcon::Info;
        if (propertyTypeIcon(returnProp, returnIcon))
        {
            UI::rowLabel("Return", returnTooltip.c_str(), false, returnIcon);
        }
        else
        {
            UI::rowLabel("Return", returnTooltip.c_str(), false);
        }
        ImGui::Unindent(dp(14.0f));
        const float labelBottom = ImGui::GetItemRectMax().y;
        ImGui::TableNextColumn();
        const bool wasReadOnly = returnProp->ifReadOnly;
        returnProp->ifReadOnly = true;
        drawPropertyValue(returnProp);
        returnProp->ifReadOnly = wasReadOnly;
        const float contentBottom =
            std::max(labelBottom, ImGui::GetItemRectMax().y);
        g_extraRowBorders.push_back(
            contentBottom + ImGui::GetStyle().CellPadding.y);
        ImGui::PopID();
    }

    ImGui::PopID();
}

void ImGUIProperty::drawPropertyValue(const ENodeMetaPropertyPtr& prop)
{
    if (prop == nullptr)
    {
        return;
    }

    if (prop->ifReadOnly)
    {
        ImGui::BeginDisabled();
    }

    const EString& typeName = prop->typeName;
    if (typeName == "int")
    {
        if (prop->ifEnum)
        {
            drawEnumProperty(prop);
        }
        else
        {
            drawIntProperty(prop);
        }
    }
    else if (typeName == "long")
    {
        drawLongProperty(prop);
    }
    else if (typeName == "double")
    {
        drawDoubleProperty(prop);
    }
    else if (typeName == "bool")
    {
        drawBoolProperty(prop);
    }
    else if (typeName == "EString")
    {
        drawStringProperty(prop);
    }
    else if (typeName == "EFileInfo")
    {
        drawFileInfoProperty(prop);
    }
    else if (typeName == "EVec2")
    {
        drawVec2Property(prop);
    }
    else if (typeName == "EVec3")
    {
        drawVec3Property(prop);
    }
    else if (typeName == "EVec4")
    {
        drawVec4Property(prop);
    }
    else if (typeName == "EColor")
    {
        drawColorProperty(prop);
    }
    else if (typeName == "EMatrix4x4")
    {
        drawMatrixProperty(prop);
    }
    else if (typeName == "Variant")
    {
        drawVariantProperty(prop);
    }
    else if (typeName == "EIntList")
    {
        drawIntListProperty(prop);
    }
    else if (typeName == "EDoubleList")
    {
        drawDoubleListProperty(prop);
    }
    else if (typeName == "EStringList")
    {
        drawStringListProperty(prop);
    }
    else if (typeName == "EBoolList")
    {
        drawBoolListProperty(prop);
    }
    else if (typeName == "ENodeRef")
    {
        drawNodeRefProperty(prop);
    }
    else if (typeName == "ENodePtr")
    {
        drawNodePtrProperty(prop);
    }
    else if (typeName == "intptr_t")
    {
        drawIntptrProperty(prop);
    }
    else
    {
        ImGui::TextDisabled("%s", typeName.c_str());
    }

    if (prop->ifReadOnly)
    {
        ImGui::EndDisabled();
    }
}

bool ImGUIProperty::drawIntProperty(const ENodeMetaPropertyPtr& prop)
{
    int value = prop->value.m_type == EVariant::INT ? prop->value.to_int() : 0;
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (inputIntWithPlusMinus("##value", &value, 1, 100))
    {
        prop->setPropertyValueAndNotify(EVariant(value));
        return true;
    }
    return false;
}

bool ImGUIProperty::drawEnumProperty(const ENodeMetaPropertyPtr& prop)
{
    const int current = prop->value.m_type == EVariant::INT
        ? prop->value.to_int() : 0;

    std::vector<int> keys;
    std::vector<EString> labels;
    int currentIndex = -1;
    for (const auto& entry : prop->enumNames)
    {
        if (entry.first == current)
        {
            currentIndex = static_cast<int>(keys.size());
        }
        keys.push_back(entry.first);
        labels.push_back(entry.second);
    }

    const char* preview = (currentIndex >= 0
        && currentIndex < static_cast<int>(labels.size()))
        ? labels[currentIndex].c_str() : "";

    int selected = currentIndex;
    ImGui::SetNextItemWidth(-FLT_MIN);
    bool changed = false;
    if (ImGui::BeginCombo("##enum", preview))
    {
        for (int i = 0; i < static_cast<int>(labels.size()); ++i)
        {
            const bool itemSelected = (i == currentIndex);
            ImGui::PushID(i);
            // 与树节点一致：选中项保持蓝色，悬停项用灰色系。
            pushSelectableItemColors(itemSelected);
            const bool clicked = ImGui::Selectable(
                labels[i].c_str(), itemSelected);
            popSelectableItemColors();
            if (clicked && !itemSelected)
            {
                selected = i;
                changed = true;
            }
            if (itemSelected)
            {
                ImGui::SetItemDefaultFocus();
            }
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }
    if (changed && selected >= 0 && selected < static_cast<int>(keys.size())
        && selected != currentIndex)
    {
        prop->setPropertyValueAndNotify(EVariant(keys[selected]));
        return true;
    }
    return false;
}

bool ImGUIProperty::drawLongProperty(const ENodeMetaPropertyPtr& prop)
{
    long value = prop->value.m_type == EVariant::LONG
        ? prop->value.to_long() : 0;
    int temp = static_cast<int>(value);
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (inputIntWithPlusMinus("##value", &temp, 1, 100))
    {
        prop->setPropertyValueAndNotify(EVariant(static_cast<long>(temp)));
        return true;
    }
    return false;
}

bool ImGUIProperty::drawDoubleProperty(const ENodeMetaPropertyPtr& prop)
{
    double value = prop->value.m_type == EVariant::DOUBLE
        ? prop->value.to_double() : 0.0;
    ImGui::SetNextItemWidth(-FLT_MIN);
    // 与 int 一致：提供步进按钮，+ 在左、- 在右。
    if (inputDoubleWithPlusMinus("##value", &value, 0.1, 1.0, "%.4f"))
    {
        prop->setPropertyValueAndNotify(EVariant(value));
        return true;
    }
    return false;
}

bool ImGUIProperty::drawBoolProperty(const ENodeMetaPropertyPtr& prop)
{
    bool value = prop->value.m_type == EVariant::BOOL
        && prop->value.to_bool();
    if (ImGui::Checkbox("##value", &value))
    {
        prop->setPropertyValueAndNotify(EVariant(value));
        return true;
    }
    return false;
}

bool ImGUIProperty::drawVec2Property(const ENodeMetaPropertyPtr& prop)
{
    EVec2 value = prop->value.m_type == EVariant::VEC2
        ? prop->value.to_EVec2() : EVec2();
    bool changed = false;
    drawAxisDouble("x", "X", tokens().error, &value.x, changed, true, 0.0f, true);
    drawAxisDouble("y", "Y", tokens().success, &value.y, changed, true, 0.0f, true);
    if (changed)
    {
        prop->setPropertyValueAndNotify(EVariant(value));
        return true;
    }
    return false;
}

bool ImGUIProperty::drawVec3Property(const ENodeMetaPropertyPtr& prop)
{
    EVec3 value = prop->value.m_type == EVariant::VEC3
        ? prop->value.to_EVec3() : EVec3();
    bool changed = false;
    drawAxisDouble("x", "X", tokens().error, &value.x, changed, true, 0.0f, true);
    drawAxisDouble("y", "Y", tokens().success, &value.y, changed, true, 0.0f, true);
    drawAxisDouble("z", "Z", tokens().accent, &value.z, changed, true, 0.0f, true);
    if (changed)
    {
        prop->setPropertyValueAndNotify(EVariant(value));
        return true;
    }
    return false;
}

bool ImGUIProperty::drawVec4Property(const ENodeMetaPropertyPtr& prop)
{
    EVec4 value = prop->value.m_type == EVariant::VEC4
        ? prop->value.to_EVec4() : EVec4();
    bool changed = false;
    drawAxisDouble("x", "X", tokens().error, &value.x, changed, true, 0.0f, true);
    drawAxisDouble("y", "Y", tokens().success, &value.y, changed, true, 0.0f, true);
    drawAxisDouble("z", "Z", tokens().accent, &value.z, changed, true, 0.0f, true);
    drawAxisDouble("w", "W", tokens().textSecondary, &value.w, changed, true, 0.0f, true);
    if (changed)
    {
        prop->setPropertyValueAndNotify(EVariant(value));
        return true;
    }
    return false;
}

bool ImGUIProperty::drawColorProperty(const ENodeMetaPropertyPtr& prop)
{
    EColor value = prop->value.m_type == EVariant::COLOR
        ? prop->value.to_EColor() : EColor();
    ImVec4 color(static_cast<float>(value.r), static_cast<float>(value.g),
                 static_cast<float>(value.b), static_cast<float>(value.a));

    // 只显示一个色块，点击色块后在弹窗中调整具体颜色。
    const ImVec2 swatchSize(dp(40.0f), ImGui::GetFrameHeight());
    bool changed = false;
    if (ImGui::ColorButton("##swatch", color, ImGuiColorEditFlags_AlphaPreview,
                           swatchSize))
    {
        ImGui::OpenPopup("##colorPicker");
    }
    if (ImGui::BeginPopup("##colorPicker"))
    {
        float colorValues[4] = {color.x, color.y, color.z, color.w};
        if (ImGui::ColorPicker4("##picker", colorValues,
                                ImGuiColorEditFlags_AlphaBar))
        {
            EColor newValue(colorValues[0], colorValues[1],
                            colorValues[2], colorValues[3]);
            prop->setPropertyValueAndNotify(EVariant(newValue));
            changed = true;
        }
        ImGui::EndPopup();
    }
    return changed;
}

bool ImGUIProperty::drawMatrixProperty(const ENodeMetaPropertyPtr& prop)
{
    const double kPi = 3.14159265358979323846;
    EMatrix4x4 value = prop->value.m_type == EVariant::MATRIX_4X4
        ? prop->value.to_EMatrix4x4() : EMatrix4x4();

    // 步骤 1：将矩阵分解为平移、缩放与旋转(Euler)，参考 UE 的 Position/Rotation/Scale 形式。
    const EVec3 translation = value.getTrans();
    const double rowLen[3] = {
        std::sqrt(value.data[0][0] * value.data[0][0]
                  + value.data[0][1] * value.data[0][1]
                  + value.data[0][2] * value.data[0][2]),
        std::sqrt(value.data[1][0] * value.data[1][0]
                  + value.data[1][1] * value.data[1][1]
                  + value.data[1][2] * value.data[1][2]),
        std::sqrt(value.data[2][0] * value.data[2][0]
                  + value.data[2][1] * value.data[2][1]
                  + value.data[2][2] * value.data[2][2]),
    };
    const double det =
        value.data[0][0] * (value.data[1][1] * value.data[2][2]
                            - value.data[1][2] * value.data[2][1])
        - value.data[0][1] * (value.data[1][0] * value.data[2][2]
                              - value.data[1][2] * value.data[2][0])
        + value.data[0][2] * (value.data[1][0] * value.data[2][1]
                              - value.data[1][1] * value.data[2][0]);

    EMatrix4x4 rotationOnly = value;
    for (int row = 0; row < 3; ++row)
    {
        const double inv = rowLen[row] > 1e-12 ? (1.0 / rowLen[row]) : 1.0;
        for (int col = 0; col < 3; ++col)
        {
            rotationOnly.data[row][col] *= inv;
        }
    }
    const EVec3 euler = rotationOnly.getEulerAngle();
    const EVec4 quat = rotationOnly.getQuat();

    double trans[3] = {translation.x, translation.y, translation.z};
    double rotDeg[3] = {euler.x * 180.0 / kPi,
                        euler.y * 180.0 / kPi,
                        euler.z * 180.0 / kPi};
    double quatArr[4] = {quat.x, quat.y, quat.z, quat.w};
    double scale[3] = {det < 0.0 ? -rowLen[0] : rowLen[0],
                       rowLen[1], rowLen[2]};

    // 步骤 2：Position / Rotation / Scale 各占一行，行内 X/Y/Z 并排（类 UE/Blender）。
    bool changed = false;
    const float indent = dp(12.0f);
    const float cellPad = ImGui::GetStyle().CellPadding.x;
    const float rightEdge = g_groupTableLeft + g_groupTableWidth - cellPad;
    const float leftEdge = ImGui::GetCursorScreenPos().x + indent;
    const float rowWidth = std::max(dp(80.0f), rightEdge - leftEdge);
    const float titleWidth = std::max({
        ImGui::CalcTextSize("Position").x,
        ImGui::CalcTextSize("Rotation").x + dp(12.0f),
        ImGui::CalcTextSize("Scale").x});
    const float titleGap = dp(8.0f);
    const float groupGap = dp(8.0f);
    const float axisLabelWidth = std::max({
        ImGui::CalcTextSize("X").x,
        ImGui::CalcTextSize("Y").x,
        ImGui::CalcTextSize("Z").x}) + dp(6.0f);
    const float axisGap = dp(4.0f);
    const float groupWidth =
        (rowWidth - titleWidth - titleGap - groupGap * 2.0f) / 3.0f;
    const float inputWidth = std::max(dp(16.0f),
        groupWidth - axisLabelWidth - axisGap);
    const float fieldsStartX = leftEdge + titleWidth + titleGap;

    auto drawRow = [&](const char* id, const char* title,
                       double eulerValues[3], double* quatValues)
    {
        ImGui::PushID(id);
        const bool isRotation = std::strcmp(id, "rotation") == 0;

        // 整体右移缩进：视觉上表现为 Matrix 属性的内部控件。
        const float rowY = ImGui::GetCursorScreenPos().y;
        const ImVec2 rowStart(leftEdge, rowY);

        if (isRotation)
        {
            // Rotation 文字连同右下角箭头整体可点击，点击后弹出 Euler / Quat 选项。
            const ImVec2 titleSize = ImGui::CalcTextSize(title);
            const float frameH = ImGui::GetFrameHeight();
            const float arrowSize = dp(10.0f);
            const ImVec2 hitSize(
                titleSize.x + dp(2.0f) + arrowSize, frameH);
            ImGui::SetCursorScreenPos(rowStart);
            ImGui::InvisibleButton("##rotMode", hitSize);
            const bool rotHovered = ImGui::IsItemHovered();
            const bool rotActive = ImGui::IsItemActive();
            if (ImGui::IsItemClicked())
            {
                ImGui::OpenPopup("##rotModePopup");
            }
            if (rotHovered || rotActive)
            {
                ImGui::GetWindowDrawList()->AddRectFilled(
                    rowStart,
                    ImVec2(rowStart.x + hitSize.x, rowStart.y + hitSize.y),
                    u32(tokens().rowHover), dp(2.0f));
            }
            ImGui::SetCursorScreenPos(rowStart);
            ImGui::PushStyleColor(ImGuiCol_Text, (rotHovered || rotActive)
                ? tokens().text : tokens().textSecondary);
            ImGui::TextUnformatted(title);
            ImGui::PopStyleColor();

            const ImVec2 arrowPos(
                rowStart.x + titleSize.x + dp(1.0f),
                rowStart.y + frameH - arrowSize - dp(1.0f));
            ImDrawList* arrowDrawList = ImGui::GetWindowDrawList();
            const ImVec2 c(arrowPos.x + arrowSize * 0.5f,
                           arrowPos.y + arrowSize * 0.5f + dp(0.5f));
            const float aw = dp(2.6f);
            const ImU32 arrowColor = u32((rotHovered || rotActive)
                ? tokens().text : tokens().textSecondary);
            arrowDrawList->AddLine(
                ImVec2(c.x - aw, c.y - aw * 0.5f),
                ImVec2(c.x, c.y + aw * 0.5f), arrowColor, dp(1.2f));
            arrowDrawList->AddLine(
                ImVec2(c.x, c.y + aw * 0.5f),
                ImVec2(c.x + aw, c.y - aw * 0.5f), arrowColor, dp(1.2f));
            // 弹窗固定在 Rotation 文字正下方。
            ImGui::SetNextWindowPos(
                ImVec2(rowStart.x,
                       rowStart.y + frameH + dp(2.0f)),
                ImGuiCond_Always);
            if (ImGui::BeginPopup("##rotModePopup"))
            {
                pushSelectableItemColors(!m_matrixRotationQuat);
                if (ImGui::Selectable("Euler", !m_matrixRotationQuat))
                {
                    m_matrixRotationQuat = false;
                }
                popSelectableItemColors();
                pushSelectableItemColors(m_matrixRotationQuat);
                if (ImGui::Selectable("Quat", m_matrixRotationQuat))
                {
                    m_matrixRotationQuat = true;
                }
                popSelectableItemColors();
                ImGui::EndPopup();
            }
        }
        else
        {
            ImGui::SetCursorScreenPos(rowStart);
            ImGui::PushStyleColor(ImGuiCol_Text, tokens().textSecondary);
            ImGui::TextUnformatted(title);
            ImGui::PopStyleColor();
        }

        // 所有行从同一列 startX 绘制输入控件，保证三行对齐。
        ImGui::SetCursorScreenPos(ImVec2(fieldsStartX, rowStart.y));
        const bool useQuat = isRotation && m_matrixRotationQuat
            && quatValues != nullptr;
        double* values = useQuat ? quatValues : eulerValues;
        drawAxisDouble("x", "X", tokens().error, &values[0],
                       changed, false, inputWidth, true);
        ImGui::SameLine(0.0f, groupGap);
        drawAxisDouble("y", "Y", tokens().success, &values[1],
                       changed, false, inputWidth, true);
        ImGui::SameLine(0.0f, groupGap);
        drawAxisDouble("z", "Z", tokens().accent, &values[2],
                       changed, false, inputWidth, true);

        if (useQuat)
        {
            // Quat 模式第二行：W 与 X 列对齐。
            const ImVec2 nextLine = ImGui::GetCursorScreenPos();
            ImGui::SetCursorScreenPos(ImVec2(fieldsStartX, nextLine.y));
            drawAxisDouble("w", "W", tokens().textSecondary, &quatValues[3],
                           changed, false, inputWidth, true);
        }
        ImGui::PopID();
    };
    drawRow("position", "Position", trans, nullptr);
    drawRow("rotation", "Rotation", rotDeg, quatArr);
    drawRow("scale", "Scale", scale, nullptr);

    if (changed)
    {
        EVec4 rotationQuat;
        if (m_matrixRotationQuat)
        {
            rotationQuat = EVec4(quatArr[0], quatArr[1], quatArr[2],
                                 quatArr[3]);
        }
        else
        {
            // 步骤 3：按 R = Rz * Ry * Rx 重组矩阵(乘缩放、填平移，保留参考系)。
            EVec4 qx;
            EVec4 qy;
            EVec4 qz;
            qx.makeRotate(rotDeg[0] * kPi / 180.0, EVec3(1.0, 0.0, 0.0));
            qy.makeRotate(rotDeg[1] * kPi / 180.0, EVec3(0.0, 1.0, 0.0));
            qz.makeRotate(rotDeg[2] * kPi / 180.0, EVec3(0.0, 0.0, 1.0));
            rotationQuat = qz * qy * qx;
        }

        EMatrix4x4 result;
        result.makeRotate(rotationQuat);
        const double s[3] = {scale[0], scale[1], scale[2]};
        for (int row = 0; row < 3; ++row)
        {
            for (int col = 0; col < 3; ++col)
            {
                result.data[row][col] *= s[row];
            }
        }
        result.setTranslate(trans[0], trans[1], trans[2]);
        result.frame = value.frame;
        prop->setPropertyValueAndNotify(EVariant(result));
        return true;
    }
    return false;
}

bool ImGUIProperty::drawStringProperty(const ENodeMetaPropertyPtr& prop)
{
    const EString text = prop->value.m_type == EVariant::STRING
        ? prop->value.to_EString() : EString();
    char buffer[512] = {};
    copyToBuffer(text, buffer, sizeof(buffer));
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::InputText("##value", buffer, sizeof(buffer)))
    {
        prop->setPropertyValueAndNotify(EVariant(EString(buffer)));
        return true;
    }
    return false;
}

namespace
{
/**构造指定 EVariant 类型的默认值(切换类型时使用)。*/
EVariant makeVariantDefault(EVariant::EVariantType type)
{
    switch (type)
    {
    case EVariant::INT:         return EVariant(0);
    case EVariant::DOUBLE:      return EVariant(0.0);
    case EVariant::BOOL:        return EVariant(false);
    case EVariant::LONG:        return EVariant(static_cast<long>(0));
    case EVariant::VEC2:        return EVariant(EVec2());
    case EVariant::VEC3:        return EVariant(EVec3());
    case EVariant::VEC4:        return EVariant(EVec4());
    case EVariant::COLOR:       return EVariant(EColor());
    case EVariant::MATRIX_4X4:  return EVariant(EMatrix4x4());
    case EVariant::STRING:      return EVariant(EString());
    case EVariant::FILEINFO:    return EVariant(EFileInfo(EString()));
    case EVariant::INT_LIST:    return EVariant(EIntList());
    case EVariant::DOUBLE_LIST: return EVariant(EDoubleList());
    case EVariant::STRING_LIST: return EVariant(EStringList());
    case EVariant::BOOL_LIST:   return EVariant(EBoolList());
    case EVariant::NODE_PTR:    return EVariant(ENodePtr());
    case EVariant::NODE_REF:    return EVariant(ENodeRef());
    case EVariant::EMPTY:
    default:                    return EVariant();
    }
}
} // namespace

bool ImGUIProperty::drawVariantProperty(const ENodeMetaPropertyPtr& prop)
{
    // Variant 属性(反射 typeName="Variant", 成员类型 EVariant):
    // 上方下拉选择 EVariant 的类型(除 Variant 外的全部类型),
    // 下方复用对应类型的具体属性控件, 随类型切换而切换。
    struct VariantTypeEntry
    {
        EVariant::EVariantType type;
        const char* label;
        const char* propertyTypeName; ///< 传给具体属性控件的 typeName; EMPTY 为空
        bool (ImGUIProperty::*draw)(const ENodeMetaPropertyPtr&); ///< 具体属性控件
    };
    static const VariantTypeEntry kEntries[] = {
        { EVariant::EMPTY,       "Empty",      nullptr,           nullptr },
        { EVariant::INT,         "Int",        "int",             &ImGUIProperty::drawIntProperty },
        { EVariant::DOUBLE,      "Double",     "double",          &ImGUIProperty::drawDoubleProperty },
        { EVariant::BOOL,        "Bool",       "bool",            &ImGUIProperty::drawBoolProperty },
        { EVariant::LONG,        "Long",       "long",            &ImGUIProperty::drawLongProperty },
        { EVariant::VEC2,        "Vec2",       "EVec2",           &ImGUIProperty::drawVec2Property },
        { EVariant::VEC3,        "Vec3",       "EVec3",           &ImGUIProperty::drawVec3Property },
        { EVariant::VEC4,        "Vec4",       "EVec4",           &ImGUIProperty::drawVec4Property },
        { EVariant::COLOR,       "Color",      "EColor",          &ImGUIProperty::drawColorProperty },
        { EVariant::MATRIX_4X4,  "Matrix4x4",  "EMatrix4x4",      &ImGUIProperty::drawMatrixProperty },
        { EVariant::STRING,      "String",     "EString",         &ImGUIProperty::drawStringProperty },
        { EVariant::FILEINFO,    "FileInfo",   "EFileInfo",       &ImGUIProperty::drawFileInfoProperty },
        { EVariant::INT_LIST,    "IntList",    "EIntList",        &ImGUIProperty::drawIntListProperty },
        { EVariant::DOUBLE_LIST, "DoubleList", "EDoubleList",     &ImGUIProperty::drawDoubleListProperty },
        { EVariant::STRING_LIST, "StringList", "EStringList",     &ImGUIProperty::drawStringListProperty },
        { EVariant::BOOL_LIST,   "BoolList",   "EBoolList",       &ImGUIProperty::drawBoolListProperty },
        { EVariant::NODE_PTR,    "NodePtr",    "ENodePtr",        &ImGUIProperty::drawNodePtrProperty },
        { EVariant::NODE_REF,    "NodeRef",    "ENodeRef",        &ImGUIProperty::drawNodeRefProperty },
    };
    const int entryCount = static_cast<int>(sizeof(kEntries) / sizeof(kEntries[0]));

    EVariant value = prop->value;
    int typeIndex = 0;
    for (int i = 0; i < entryCount; ++i)
    {
        if (kEntries[i].type == value.m_type)
        {
            typeIndex = i;
            break;
        }
    }

    bool changed = false;
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::BeginCombo("##variantType", kEntries[typeIndex].label))
    {
        for (int i = 0; i < entryCount; ++i)
        {
            const bool itemSelected = (i == typeIndex);
            ImGui::PushID(i);
            pushSelectableItemColors(itemSelected);
            const bool clicked = ImGui::Selectable(kEntries[i].label, itemSelected);
            popSelectableItemColors();
            if (clicked && !itemSelected)
            {
                value = makeVariantDefault(kEntries[i].type);
                typeIndex = i;
                changed = true;
            }
            if (itemSelected)
            {
                ImGui::SetItemDefaultFocus();
            }
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }

    // 具体属性控件随当前 EVariant 类型切换: 用临时属性元信息复用各类型的控件。
    const VariantTypeEntry& entry = kEntries[typeIndex];
    if (entry.draw != nullptr && entry.propertyTypeName != nullptr)
    {
        ENodeMetaPropertyPtr subProp(new ENodeMetaProperty());
        subProp->typeName = entry.propertyTypeName;
        subProp->value = value;
        if ((this->*entry.draw)(subProp))
        {
            value = subProp->value;
            changed = true;
        }
    }
    else
    {
        ImGui::TextDisabled("Empty");
    }

    if (changed)
    {
        prop->setPropertyValueAndNotify(value);
        return true;
    }
    return false;
}

bool ImGUIProperty::drawFileInfoProperty(const ENodeMetaPropertyPtr& prop)
{
    // EFileInfo 属性(FILEINFO): 可编辑路径框 + Browse 按钮(系统文件选择对话框)。
    const EString path = prop->value.m_type == EVariant::FILEINFO
        ? prop->value.to_EFileInfo().getFilePath() : EString();

    char buffer[512] = {};
    copyToBuffer(path, buffer, sizeof(buffer));
    const char* browseLabel = "Browse...";
    const ImGuiStyle& style = ImGui::GetStyle();
    const float buttonWidth = ImGui::CalcTextSize(browseLabel).x
        + style.FramePadding.x * 2.0f;
    const float inputWidth = std::max(
        ImGui::GetContentRegionAvail().x - buttonWidth - style.ItemSpacing.x,
        dp(80.0f));
    ImGui::SetNextItemWidth(inputWidth);
    if (ImGui::InputText("##fileInfoPath", buffer, sizeof(buffer)))
    {
        prop->setPropertyValueAndNotify(EVariant(EFileInfo(EString(buffer))));
        return true;
    }
    ImGui::SameLine();
    if (ImGui::Button(browseLabel))
    {
        // 以当前路径所在目录作为对话框初始目录。
        EString dir;
        if (!path.empty())
        {
            EFileInfo current(path);
            dir = current.getDir();
        }
        const EString chosen =
            EFileDialog::getOpenFileName("Select File", dir);
        if (!chosen.empty())
        {
            prop->setPropertyValueAndNotify(EVariant(EFileInfo(chosen)));
            return true;
        }
    }
    return false;
}

bool ImGUIProperty::drawIntptrProperty(const ENodeMetaPropertyPtr& prop)
{
    const intptr_t raw = prop->value.m_type == EVariant::NODE_PTR
        ? prop->value.to_intptr_t() : 0;
    ImGui::TextDisabled("%p", reinterpret_cast<void*>(raw));
    return false;
}

bool ImGUIProperty::drawNodePtrProperty(const ENodeMetaPropertyPtr& prop)
{
    // ENodePtr 属性: 经 EVariant 的 NODE_PTR 通道取目标节点裸指针;
    // 显示 Detail 按钮, 点击后在点击处弹出独立的 ImGUIProperty 显示目标节点属性。
    ENode* node = prop->value.m_type == EVariant::NODE_PTR
        ? prop->value.to_ENode() : nullptr;

    if (node == nullptr)
    {
        ImGui::BeginDisabled();
    }
    if (ImGui::Button("Detail") && node != nullptr)
    {
        m_detailNode = ENodePtr(node); // 弹窗期间强引用保活目标节点
        m_detailPosX = ImGui::GetMousePos().x;
        m_detailPosY = ImGui::GetMousePos().y;
        m_detailProperty.reset(new ImGUIProperty());
        m_detailProperty->m_model = m_model;
        ImGui::OpenPopup("##ENodePtrDetail");
    }
    if (node == nullptr)
    {
        ImGui::EndDisabled();
    }

    // 弹窗需与 OpenPopup 同一 ID 作用域(属性行 PushID 内)。
    ImGui::SetNextWindowPos(ImVec2(m_detailPosX, m_detailPosY), ImGuiCond_Appearing);
    ImGui::SetNextWindowSize(ImVec2(dp(420.0f), dp(480.0f)), ImGuiCond_Appearing);
    if (ImGui::BeginPopup("##ENodePtrDetail"))
    {
        if (m_detailProperty != nullptr && m_detailNode != nullptr)
        {
            m_detailProperty->drawNodeBody(m_detailNode);
        }
        ImGui::EndPopup();
    }
    else if (!ImGui::IsPopupOpen("##ENodePtrDetail"))
    {
        // 弹窗已关闭: 释放弹窗属性面板与目标节点强引用。
        m_detailProperty.reset();
        m_detailNode = ENodePtr();
    }
    return false;
}

bool ImGUIProperty::drawNodeRefProperty(const ENodeMetaPropertyPtr& prop)
{
    std::vector<ENodePtr> items;
    if (m_model != nullptr)
    {
        collectModelNodes(m_model->getRoot(), items);
    }

    // 当前引用值: ENodeRef 记录目标 id + 类型名 + 指针(未解析也可按 id 匹配)。
    ENodeRef currentRef;
    if (prop->value.m_type == EVariant::NODE_REF)
    {
        currentRef = prop->value.to_ENodeRef();
    }
    const int currentId = currentRef.getId();
    const EString currentTypeName = currentRef.getTypeName();

    // 只显示符合 ENodeRef 目标类型的 item: 按 EManager::isTypeOf 考虑父类/子类(is-a)关系;
    // 类型名为空表示不限定类型, 显示全部。
    if (!currentTypeName.empty())
    {
        EManager* manager = EManager::instance();
        if (manager != nullptr)
        {
            items.erase(
                std::remove_if(items.begin(), items.end(),
                    [manager, &currentTypeName](const ENodePtr& item)
                    {
                        const EString itemTypeName =
                            item->getOrCreatMeta()->getClassName();
                        return !manager->isTypeOf(itemTypeName, currentTypeName);
                    }),
                items.end());
        }
    }

    std::vector<EString> labels;
    labels.push_back("None");
    int currentIndex = currentId <= 0 ? 0 : -1;
    for (const ENodePtr& item : items)
    {
        labels.push_back(item->getName());
        if (currentId > 0 && item->getId() == currentId)
        {
            currentIndex = static_cast<int>(labels.size() - 1);
        }
    }
    const char* preview = (currentIndex >= 0
        && currentIndex < static_cast<int>(labels.size()))
        ? labels[currentIndex].c_str() : "";

    int selected = -1;
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::BeginCombo("##itemRef", preview))
    {
        if (ImGui::IsWindowAppearing())
        {
            m_itemRefSearch[0] = '\0';
            ImGui::SetKeyboardFocusHere();
        }
        UI::searchField("##itemRefSearch", m_itemRefSearch,
                        IM_ARRAYSIZE(m_itemRefSearch), "Search...");
        ImGui::Separator();
        for (int i = 0; i < static_cast<int>(labels.size()); ++i)
        {
            if (!containsIgnoreCase(labels[i], m_itemRefSearch))
            {
                continue;
            }
            const bool itemSelected = (i == currentIndex);
            ImGui::PushID(i);
            // 与树节点/枚举下拉一致：选中项蓝色，悬停项灰色系。
            pushSelectableItemColors(itemSelected);
            const bool clicked = ImGui::Selectable(labels[i].c_str(), itemSelected);
            popSelectableItemColors();
            if (clicked)
            {
                selected = i;
            }
            if (itemSelected)
            {
                ImGui::SetItemDefaultFocus();
            }
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }
    if (selected >= 0 && selected != currentIndex)
    {
        ENodeRef newRef;
        if (selected == 0)
        {
            // 选择 None: 保持原目标类型名, 只清掉 id/指针
            newRef.setTypeName(currentTypeName);
        }
        else
        {
            ENode* chosen = items[static_cast<size_t>(selected - 1)].get();
            newRef = ENodeRef(chosen); // 自动带 id + 具体类型名 + 指针
        }
        prop->setPropertyValueAndNotify(EVariant(newRef));
        return true;
    }
    return false;
}

bool ImGUIProperty::drawIntListProperty(const ENodeMetaPropertyPtr& prop)
{
    EIntList list = prop->value.m_type == EVariant::INT_LIST
        ? prop->value.to_EIntList() : EIntList();

    bool changed = false;
    int removeIndex = -1;
    const void* dragOwner = prop.get();
    const ImVec2 listOrigin = ImGui::GetCursorScreenPos();
    const float listWidth = ImGui::GetContentRegionAvail().x;
    const float rowHeight = ImGui::GetFrameHeight();
    std::vector<ImVec2> rowRanges;
    for (size_t i = 0; i < list.size(); ++i)
    {
        ImGui::PushID(static_cast<int>(i));
        const ImVec2 rowStart = ImGui::GetCursorScreenPos();
        listDragHandle(dragOwner, static_cast<int>(i),
                       rowStart, rowHeight, rowRanges);
        ImGui::SameLine(0.0f, dp(4.0f));
        int item = list[i];
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - dp(32.0f));
        if (inputIntWithPlusMinus("##item", &item, 1, 100))
        {
            list[i] = item;
            changed = true;
        }
        ImGui::SameLine(0.0f, dp(4.0f));
        if (ImGui::Button("x", ImVec2(dp(24.0f), 0.0f)))
        {
            removeIndex = static_cast<int>(i);
        }
        ImGui::PopID();
    }
    int dragFrom = -1;
    int dragTo = -1;
    if (finishListDragReorder(dragOwner, static_cast<int>(list.size()),
                              rowRanges, listOrigin, listWidth,
                              dragFrom, dragTo))
    {
        const int moved = list[dragFrom];
        list.erase(list.begin() + dragFrom);
        list.insert(list.begin() + dragTo, moved);
        changed = true;
    }
    if (removeIndex >= 0)
    {
        list.erase(list.begin() + removeIndex);
        changed = true;
    }
    if (ImGui::Button("+ Add"))
    {
        list.push_back(0);
        changed = true;
    }
    if (changed)
    {
        prop->setPropertyValueAndNotify(EVariant(list));
        return true;
    }
    return false;
}

bool ImGUIProperty::drawDoubleListProperty(const ENodeMetaPropertyPtr& prop)
{
    EDoubleList list = prop->value.m_type == EVariant::DOUBLE_LIST
        ? prop->value.to_EDoubleList() : EDoubleList();

    bool changed = false;
    int removeIndex = -1;
    const void* dragOwner = prop.get();
    const ImVec2 listOrigin = ImGui::GetCursorScreenPos();
    const float listWidth = ImGui::GetContentRegionAvail().x;
    const float rowHeight = ImGui::GetFrameHeight();
    std::vector<ImVec2> rowRanges;
    for (size_t i = 0; i < list.size(); ++i)
    {
        ImGui::PushID(static_cast<int>(i));
        const ImVec2 rowStart = ImGui::GetCursorScreenPos();
        listDragHandle(dragOwner, static_cast<int>(i),
                       rowStart, rowHeight, rowRanges);
        ImGui::SameLine(0.0f, dp(4.0f));
        double item = list[i];
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - dp(32.0f));
        if (inputDoubleWithPlusMinus("##item", &item, 0.1, 1.0, "%.4f"))
        {
            list[i] = item;
            changed = true;
        }
        ImGui::SameLine(0.0f, dp(4.0f));
        if (ImGui::Button("x", ImVec2(dp(24.0f), 0.0f)))
        {
            removeIndex = static_cast<int>(i);
        }
        ImGui::PopID();
    }
    int dragFrom = -1;
    int dragTo = -1;
    if (finishListDragReorder(dragOwner, static_cast<int>(list.size()),
                              rowRanges, listOrigin, listWidth,
                              dragFrom, dragTo))
    {
        const double moved = list[dragFrom];
        list.erase(list.begin() + dragFrom);
        list.insert(list.begin() + dragTo, moved);
        changed = true;
    }
    if (removeIndex >= 0)
    {
        list.erase(list.begin() + removeIndex);
        changed = true;
    }
    if (ImGui::Button("+ Add"))
    {
        list.push_back(0.0);
        changed = true;
    }
    if (changed)
    {
        prop->setPropertyValueAndNotify(EVariant(list));
        return true;
    }
    return false;
}

bool ImGUIProperty::drawStringListProperty(const ENodeMetaPropertyPtr& prop)
{
    EStringList list = prop->value.m_type == EVariant::STRING_LIST
        ? prop->value.to_EStringList() : EStringList();

    bool changed = false;
    int removeIndex = -1;
    const void* dragOwner = prop.get();
    const ImVec2 listOrigin = ImGui::GetCursorScreenPos();
    const float listWidth = ImGui::GetContentRegionAvail().x;
    const float rowHeight = ImGui::GetFrameHeight();
    std::vector<ImVec2> rowRanges;
    for (size_t i = 0; i < list.size(); ++i)
    {
        ImGui::PushID(static_cast<int>(i));
        const ImVec2 rowStart = ImGui::GetCursorScreenPos();
        listDragHandle(dragOwner, static_cast<int>(i),
                       rowStart, rowHeight, rowRanges);
        ImGui::SameLine(0.0f, dp(4.0f));
        char buffer[256] = {};
        copyToBuffer(list[i], buffer, sizeof(buffer));
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - dp(32.0f));
        if (ImGui::InputText("##item", buffer, sizeof(buffer)))
        {
            list[i] = EString(buffer);
            changed = true;
        }
        ImGui::SameLine(0.0f, dp(4.0f));
        if (ImGui::Button("x", ImVec2(dp(24.0f), 0.0f)))
        {
            removeIndex = static_cast<int>(i);
        }
        ImGui::PopID();
    }
    int dragFrom = -1;
    int dragTo = -1;
    if (finishListDragReorder(dragOwner, static_cast<int>(list.size()),
                              rowRanges, listOrigin, listWidth,
                              dragFrom, dragTo))
    {
        const EString moved = list[dragFrom];
        list.erase(list.begin() + dragFrom);
        list.insert(list.begin() + dragTo, moved);
        changed = true;
    }
    if (removeIndex >= 0)
    {
        list.erase(list.begin() + removeIndex);
        changed = true;
    }
    if (ImGui::Button("+ Add"))
    {
        list.push_back(EString());
        changed = true;
    }
    if (changed)
    {
        prop->setPropertyValueAndNotify(EVariant(list));
        return true;
    }
    return false;
}

bool ImGUIProperty::drawBoolListProperty(const ENodeMetaPropertyPtr& prop)
{
    EBoolList list = prop->value.m_type == EVariant::BOOL_LIST
        ? prop->value.to_EBoolList() : EBoolList();

    bool changed = false;
    int removeIndex = -1;
    const void* dragOwner = prop.get();
    const ImVec2 listOrigin = ImGui::GetCursorScreenPos();
    const float listWidth = ImGui::GetContentRegionAvail().x;
    const float rowHeight = ImGui::GetFrameHeight();
    std::vector<ImVec2> rowRanges;
    for (size_t i = 0; i < list.size(); ++i)
    {
        ImGui::PushID(static_cast<int>(i));
        const ImVec2 rowStart = ImGui::GetCursorScreenPos();
        listDragHandle(dragOwner, static_cast<int>(i),
                       rowStart, rowHeight, rowRanges);
        ImGui::SameLine(0.0f, dp(4.0f));
        bool item = list[i];
        if (ImGui::Checkbox("##item", &item))
        {
            list[i] = item;
            changed = true;
        }
        ImGui::SameLine(0.0f, dp(4.0f));
        ImGui::TextUnformatted(list[i] ? "true" : "false");
        ImGui::SameLine(0.0f, dp(4.0f));
        if (ImGui::Button("x", ImVec2(dp(24.0f), 0.0f)))
        {
            removeIndex = static_cast<int>(i);
        }
        ImGui::PopID();
    }
    int dragFrom = -1;
    int dragTo = -1;
    if (finishListDragReorder(dragOwner, static_cast<int>(list.size()),
                              rowRanges, listOrigin, listWidth,
                              dragFrom, dragTo))
    {
        const bool moved = list[dragFrom];
        list.erase(list.begin() + dragFrom);
        list.insert(list.begin() + dragTo, moved);
        changed = true;
    }
    if (removeIndex >= 0)
    {
        list.erase(list.begin() + removeIndex);
        changed = true;
    }
    if (ImGui::Button("+ Add"))
    {
        list.push_back(false);
        changed = true;
    }
    if (changed)
    {
        prop->setPropertyValueAndNotify(EVariant(list));
        return true;
    }
    return false;
}

} // namespace PluginUIImgui
