// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "ImGUIPropertyPanel.h"

#include "ImGUIFonts.h"
#include "ImGUITheme.h"
#include "ImGUIWidgets.h"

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
    pushTableStyle();
    const ImGuiTableFlags flags =
        ImGuiTableFlags_SizingStretchProp
        | ImGuiTableFlags_BordersInnerH
        | ImGuiTableFlags_NoPadOuterX;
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

void drawAxisDouble(const char* id, const char* axisLabel,
                    const ImVec4& axisColor, double* value, bool& changed)
{
    ImGui::PushID(id);
    ImGui::PushStyleColor(ImGuiCol_Text, axisColor);
    ImGui::TextUnformatted(axisLabel);
    ImGui::PopStyleColor();
    ImGui::SameLine(0.0f, dp(4.0f));
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::InputDouble("##value", value, 0.0, 0.0, "%.4f"))
    {
        changed = true;
    }
    ImGui::PopID();
}

void copyToBuffer(const EString& text, char* buffer, size_t size)
{
    const size_t len = text.size() < size - 1 ? text.size() : size - 1;
    std::memcpy(buffer, text.c_str(), len);
    buffer[len] = '\0';
}

void collectModelItems(const EItemPtr& item, std::vector<EItemPtr>& out)
{
    if (item == nullptr)
    {
        return;
    }
    out.push_back(item);
    for (size_t i = 0; i < item->getChildCount(); ++i)
    {
        collectModelItems(item->getChild(static_cast<int>(i)), out);
    }
}

} // namespace

void ImGUIPropertyPanel::setModel(const EModelPtr& model)
{
    m_model = model;
}

void ImGUIPropertyPanel::draw()
{
    // 步骤 0：从模型获取最后选中的对象，与本地当前项不同时更新。
    EItemPtr selectedItem;
    if (m_model != nullptr)
    {
        selectedItem = m_model->getLastSelection();
    }
    if (selectedItem != m_currentItem)
    {
        m_currentItem = selectedItem;
    }

    // 步骤 1：创建 Inspector 面板窗口并绘制属性搜索框。
    ImGui::Begin("Inspector");

    UI::searchField("##PropertySearch", m_search,
                    IM_ARRAYSIZE(m_search), "Search properties...");
    ImGui::Spacing();

    if (m_currentItem == nullptr)
    {
        ImGui::TextDisabled("No selection");
        ImGui::End();
        return;
    }

    // 步骤 2：从当前 item 的 meta 获取属性与函数，统一刷新属性快照。
    EItemMetaPtr meta = m_currentItem->getOrCreatMeta();
    if (meta == nullptr)
    {
        ImGui::TextDisabled("No meta");
        ImGui::End();
        return;
    }

    for (size_t i = 0; i < meta->getPropertyCount(); ++i)
    {
        EItemMetaPropertyPtr prop = meta->getProperty(static_cast<int>(i));
        if (prop != nullptr)
        {
            prop->getPropertyValue(prop->value);
        }
    }

    // 属性组可见性：当前项及其祖先链上被隐藏的组不显示。
    auto groupVisible = [this](const EString& group) -> bool
    {
        EItem* item = m_currentItem.get();
        while (item != nullptr)
        {
            EItemMetaPtr itemMeta = item->getOrCreatMeta();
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
        EItemMetaFunctionPtr fun;
        EItemMetaPropertyPtr prop;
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
        EItemMetaFunctionPtr fun = meta->getFunction(static_cast<int>(i));
        if (fun == nullptr
            || fun->getFunType() == EItemMetaFunction::CONSTRUCTOR)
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
        EItemMetaPropertyPtr prop = meta->getProperty(static_cast<int>(i));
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

    // 步骤 5：结束 Inspector 面板窗口。
    ImGui::End();
}

void ImGUIPropertyPanel::drawPropertyRow(const EItemMetaPropertyPtr& prop)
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
    UI::rowLabel(prop->name.c_str(), tooltip.c_str(), prop->ifReadOnly);

    ImGui::TableNextColumn();
    drawPropertyValue(prop);
    ImGui::PopID();
}

void ImGUIPropertyPanel::drawFunctionRow(const EItemMetaFunctionPtr& fun)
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
    UI::rowLabel(fun->getName().c_str(),
                 tooltip.empty() ? nullptr : tooltip.c_str(), false);

    ImGui::TableNextColumn();
    const bool callable = fun->getPropertyCount() == 0;
    if (!callable)
    {
        ImGui::BeginDisabled();
    }
    if (UI::iconTextButton("##call", UiIcon::Select, "Call"))
    {
        EVariant result;
        fun->call(&result);
    }
    if (!callable)
    {
        ImGui::EndDisabled();
        ImGui::SetItemTooltip("Functions with parameters are not supported yet");
    }
    ImGui::PopID();
}

void ImGUIPropertyPanel::drawPropertyValue(const EItemMetaPropertyPtr& prop)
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
    else if (typeName == "EVariant")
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

bool ImGUIPropertyPanel::drawIntProperty(const EItemMetaPropertyPtr& prop)
{
    int value = prop->value.m_type == EVariant::INT ? prop->value.to_int() : 0;
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::InputInt("##value", &value))
    {
        prop->setPropertyValueAndNotify(EVariant(value));
        return true;
    }
    return false;
}

bool ImGUIPropertyPanel::drawEnumProperty(const EItemMetaPropertyPtr& prop)
{
    const int current = prop->value.m_type == EVariant::INT
        ? prop->value.to_int() : 0;

    std::vector<int> keys;
    std::vector<EString> labels;
    int currentIndex = -1;
    std::string combined;
    for (const auto& entry : prop->enumNames)
    {
        if (entry.first == current)
        {
            currentIndex = static_cast<int>(keys.size());
        }
        keys.push_back(entry.first);
        labels.push_back(entry.second);
        combined += entry.second;
        combined.push_back('\0');
    }
    combined.push_back('\0');

    int selected = currentIndex;
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::Combo("##enum", &selected, combined.c_str()))
    {
        if (selected >= 0 && selected < static_cast<int>(keys.size())
            && selected != currentIndex)
        {
            prop->setPropertyValueAndNotify(EVariant(keys[selected]));
            return true;
        }
    }
    return false;
}

bool ImGUIPropertyPanel::drawLongProperty(const EItemMetaPropertyPtr& prop)
{
    long value = prop->value.m_type == EVariant::LONG
        ? prop->value.to_long() : 0;
    int temp = static_cast<int>(value);
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::InputInt("##value", &temp))
    {
        prop->setPropertyValueAndNotify(EVariant(static_cast<long>(temp)));
        return true;
    }
    return false;
}

bool ImGUIPropertyPanel::drawDoubleProperty(const EItemMetaPropertyPtr& prop)
{
    double value = prop->value.m_type == EVariant::DOUBLE
        ? prop->value.to_double() : 0.0;
    ImGui::SetNextItemWidth(-FLT_MIN);
    // 与 int 一致：提供 +/- 步进按钮。
    if (ImGui::InputDouble("##value", &value, 0.1, 1.0, "%.4f"))
    {
        prop->setPropertyValueAndNotify(EVariant(value));
        return true;
    }
    return false;
}

bool ImGUIPropertyPanel::drawBoolProperty(const EItemMetaPropertyPtr& prop)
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

bool ImGUIPropertyPanel::drawVec2Property(const EItemMetaPropertyPtr& prop)
{
    EVec2 value = prop->value.m_type == EVariant::VEC2
        ? prop->value.to_EVec2() : EVec2();
    bool changed = false;
    drawAxisDouble("x", "X", tokens().error, &value.x, changed);
    drawAxisDouble("y", "Y", tokens().success, &value.y, changed);
    if (changed)
    {
        prop->setPropertyValueAndNotify(EVariant(value));
        return true;
    }
    return false;
}

bool ImGUIPropertyPanel::drawVec3Property(const EItemMetaPropertyPtr& prop)
{
    EVec3 value = prop->value.m_type == EVariant::VEC3
        ? prop->value.to_EVec3() : EVec3();
    bool changed = false;
    drawAxisDouble("x", "X", tokens().error, &value.x, changed);
    drawAxisDouble("y", "Y", tokens().success, &value.y, changed);
    drawAxisDouble("z", "Z", tokens().accent, &value.z, changed);
    if (changed)
    {
        prop->setPropertyValueAndNotify(EVariant(value));
        return true;
    }
    return false;
}

bool ImGUIPropertyPanel::drawVec4Property(const EItemMetaPropertyPtr& prop)
{
    EVec4 value = prop->value.m_type == EVariant::VEC4
        ? prop->value.to_EVec4() : EVec4();
    bool changed = false;
    drawAxisDouble("x", "X", tokens().error, &value.x, changed);
    drawAxisDouble("y", "Y", tokens().success, &value.y, changed);
    drawAxisDouble("z", "Z", tokens().accent, &value.z, changed);
    drawAxisDouble("w", "W", tokens().textSecondary, &value.w, changed);
    if (changed)
    {
        prop->setPropertyValueAndNotify(EVariant(value));
        return true;
    }
    return false;
}

bool ImGUIPropertyPanel::drawColorProperty(const EItemMetaPropertyPtr& prop)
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

bool ImGUIPropertyPanel::drawMatrixProperty(const EItemMetaPropertyPtr& prop)
{
    const double kPi = 3.14159265358979323846;
    EMatrix4x4 value = prop->value.m_type == EVariant::MATRIX_4X4
        ? prop->value.to_EMatrix4x4() : EMatrix4x4();

    // 步骤 1：将矩阵分解为平移、缩放与旋转(Euler)，参考 UE 的 Location/Rotation/Scale 形式。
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

    double trans[3] = {translation.x, translation.y, translation.z};
    double rotDeg[3] = {euler.x * 180.0 / kPi,
                        euler.y * 180.0 / kPi,
                        euler.z * 180.0 / kPi};
    double scale[3] = {det < 0.0 ? -rowLen[0] : rowLen[0],
                       rowLen[1], rowLen[2]};

    // 步骤 2：绘制 Location / Rotation / Scale 九宫格形式的数值输入。
    bool changed = false;
    ImGui::PushID("location");
    ImGui::TextDisabled("Location");
    drawAxisDouble("x", "X", tokens().error, &trans[0], changed);
    drawAxisDouble("y", "Y", tokens().success, &trans[1], changed);
    drawAxisDouble("z", "Z", tokens().accent, &trans[2], changed);
    ImGui::PopID();

    ImGui::PushID("rotation");
    ImGui::TextDisabled("Rotation");
    drawAxisDouble("x", "X", tokens().error, &rotDeg[0], changed);
    drawAxisDouble("y", "Y", tokens().success, &rotDeg[1], changed);
    drawAxisDouble("z", "Z", tokens().accent, &rotDeg[2], changed);
    ImGui::PopID();

    ImGui::PushID("scale");
    ImGui::TextDisabled("Scale");
    drawAxisDouble("x", "X", tokens().error, &scale[0], changed);
    drawAxisDouble("y", "Y", tokens().success, &scale[1], changed);
    drawAxisDouble("z", "Z", tokens().accent, &scale[2], changed);
    ImGui::PopID();

    if (changed)
    {
        // 步骤 3：按 R = Rz * Ry * Rx 重组矩阵(乘缩放、填平移，保留参考系)。
        EVec4 qx;
        EVec4 qy;
        EVec4 qz;
        qx.makeRotate(rotDeg[0] * kPi / 180.0, EVec3(1.0, 0.0, 0.0));
        qy.makeRotate(rotDeg[1] * kPi / 180.0, EVec3(0.0, 1.0, 0.0));
        qz.makeRotate(rotDeg[2] * kPi / 180.0, EVec3(0.0, 0.0, 1.0));
        const EVec4 quat = qz * qy * qx;

        EMatrix4x4 result;
        result.makeRotate(quat);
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

bool ImGUIPropertyPanel::drawStringProperty(const EItemMetaPropertyPtr& prop)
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

bool ImGUIPropertyPanel::drawIntptrProperty(const EItemMetaPropertyPtr& prop)
{
    if (prop->ifItemRef)
    {
        return drawItemRefProperty(prop);
    }
    const intptr_t raw = prop->value.m_type == EVariant::INTPTR_T
        ? prop->value.to_intptr_t() : 0;
    ImGui::TextDisabled("%p", reinterpret_cast<void*>(raw));
    return false;
}

bool ImGUIPropertyPanel::drawItemRefProperty(const EItemMetaPropertyPtr& prop)
{
    std::vector<EItemPtr> items;
    if (m_model != nullptr)
    {
        collectModelItems(m_model->getRoot(), items);
    }

    const intptr_t current = prop->value.m_type == EVariant::INTPTR_T
        ? prop->value.to_intptr_t() : 0;

    std::vector<EString> labels;
    labels.push_back("None");
    int currentIndex = current == 0 ? 0 : -1;
    for (const EItemPtr& item : items)
    {
        labels.push_back(item->getName());
        if (reinterpret_cast<intptr_t>(item.get()) == current)
        {
            currentIndex = static_cast<int>(labels.size() - 1);
        }
    }

    std::string combined;
    for (const EString& label : labels)
    {
        combined += label;
        combined.push_back('\0');
    }
    combined.push_back('\0');

    int selected = currentIndex;
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::Combo("##itemRef", &selected, combined.c_str()))
    {
        if (selected != currentIndex && selected >= 0)
        {
            EItem* chosen = selected == 0
                ? nullptr : items[static_cast<size_t>(selected - 1)].get();
            prop->setPropertyValueAndNotify(
                EVariant(reinterpret_cast<intptr_t>(chosen)));
            return true;
        }
    }
    return false;
}

bool ImGUIPropertyPanel::drawVariantProperty(const EItemMetaPropertyPtr& prop)
{
    EVariant value = prop->value;

    int typeIndex = 5;
    switch (value.m_type)
    {
    case EVariant::EMPTY:  typeIndex = 0; break;
    case EVariant::STRING: typeIndex = 1; break;
    case EVariant::INT:    typeIndex = 2; break;
    case EVariant::DOUBLE: typeIndex = 3; break;
    case EVariant::BOOL:   typeIndex = 4; break;
    default:               typeIndex = 5; break;
    }

    bool changed = false;
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::Combo("##variantType", &typeIndex,
                     "Empty\0String\0Int\0Double\0Bool\0Other\0"))
    {
        switch (typeIndex)
        {
        case 0: value = EVariant(); break;
        case 1: value = EVariant(EString()); break;
        case 2: value = EVariant(0); break;
        case 3: value = EVariant(0.0); break;
        case 4: value = EVariant(false); break;
        default: break;
        }
        changed = true;
    }

    switch (value.m_type)
    {
    case EVariant::STRING:
    {
        char buffer[256] = {};
        copyToBuffer(value.to_EString(), buffer, sizeof(buffer));
        ImGui::SetNextItemWidth(-FLT_MIN);
        if (ImGui::InputText("##variantString", buffer, sizeof(buffer)))
        {
            value = EVariant(EString(buffer));
            changed = true;
        }
        break;
    }
    case EVariant::INT:
    {
        int intValue = value.to_int();
        ImGui::SetNextItemWidth(-FLT_MIN);
        if (ImGui::InputInt("##variantInt", &intValue))
        {
            value = EVariant(intValue);
            changed = true;
        }
        break;
    }
    case EVariant::DOUBLE:
    {
        double doubleValue = value.to_double();
        ImGui::SetNextItemWidth(-FLT_MIN);
        if (ImGui::InputDouble("##variantDouble", &doubleValue, 0.0, 0.0, "%.4f"))
        {
            value = EVariant(doubleValue);
            changed = true;
        }
        break;
    }
    case EVariant::BOOL:
    {
        bool boolValue = value.to_bool();
        if (ImGui::Checkbox("##variantBool", &boolValue))
        {
            value = EVariant(boolValue);
            changed = true;
        }
        break;
    }
    case EVariant::EMPTY:
        break;
    default:
        ImGui::TextDisabled("%s", value.getStrForDisplay().c_str());
        break;
    }

    if (changed)
    {
        prop->setPropertyValueAndNotify(value);
        return true;
    }
    return false;
}

bool ImGUIPropertyPanel::drawIntListProperty(const EItemMetaPropertyPtr& prop)
{
    EIntList list = prop->value.m_type == EVariant::INT_LIST
        ? prop->value.to_EIntList() : EIntList();

    bool changed = false;
    int removeIndex = -1;
    for (size_t i = 0; i < list.size(); ++i)
    {
        ImGui::PushID(static_cast<int>(i));
        int item = list[i];
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - dp(32.0f));
        if (ImGui::InputInt("##item", &item))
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

bool ImGUIPropertyPanel::drawDoubleListProperty(const EItemMetaPropertyPtr& prop)
{
    EDoubleList list = prop->value.m_type == EVariant::DOUBLE_LIST
        ? prop->value.to_EDoubleList() : EDoubleList();

    bool changed = false;
    int removeIndex = -1;
    for (size_t i = 0; i < list.size(); ++i)
    {
        ImGui::PushID(static_cast<int>(i));
        double item = list[i];
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - dp(32.0f));
        if (ImGui::InputDouble("##item", &item, 0.1, 1.0, "%.4f"))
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

bool ImGUIPropertyPanel::drawStringListProperty(const EItemMetaPropertyPtr& prop)
{
    EStringList list = prop->value.m_type == EVariant::STRING_LIST
        ? prop->value.to_EStringList() : EStringList();

    bool changed = false;
    int removeIndex = -1;
    for (size_t i = 0; i < list.size(); ++i)
    {
        ImGui::PushID(static_cast<int>(i));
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

} // namespace PluginUIImgui
