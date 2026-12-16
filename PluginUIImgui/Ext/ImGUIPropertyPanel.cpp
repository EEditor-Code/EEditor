// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "ImGUIPropertyPanel.h"

#include "ImGUITheme.h"
#include "ImGUIWidgets.h"

#include "imgui.h"

#include <cfloat>
#include <cmath>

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

/**开始一行：标签列(可选行尾 reset 图标)，然后进入值列。返回 reset 是否被点击。*/
bool beginRow(const char* label, const char* tooltip,
              const char* resetId = nullptr, bool locked = false)
{
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    UI::rowLabel(label, tooltip, locked);
    bool resetClicked = false;
    if (resetId != nullptr)
    {
        ImGui::SameLine(0.0f, dp(4.0f));
        resetClicked = UI::resetButton(resetId);
    }
    ImGui::TableNextColumn();
    return resetClicked;
}

void axisFloat(const char* id, const char* axisLabel,
               const ImVec4& axisColor, float* value)
{
    ImGui::PushStyleColor(ImGuiCol_Text, axisColor);
    ImGui::TextUnformatted(axisLabel);
    ImGui::PopStyleColor();
    ImGui::SameLine(0.0f, dp(4.0f));
    ImGui::PushID(id);
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputFloat("##value", value, 0.0f, 0.0f, "%.4f");
    ImGui::PopID();
}

void vec3Rows(const char* idPrefix, float values[3])
{
    axisFloat(idPrefix, "X", tokens().error, &values[0]);
    ImGui::PushID(1);
    axisFloat("x", "Y", tokens().success, &values[1]);
    ImGui::PopID();
    ImGui::PushID(2);
    axisFloat("y", "Z", tokens().accent, &values[2]);
    ImGui::PopID();
}

void vec4Rows(const char* idPrefix, float values[4])
{
    vec3Rows(idPrefix, values);
    ImGui::PushID(3);
    axisFloat("z", "W", tokens().textSecondary, &values[3]);
    ImGui::PopID();
}

bool nearlyEqual(float a, float b)
{
    return std::fabs(a - b) <= 1e-6f;
}

template <int N>
bool changedArray(const float (&values)[N], const float (&defaults)[N])
{
    for (int i = 0; i < N; ++i)
    {
        if (!nearlyEqual(values[i], defaults[i]))
        {
            return true;
        }
    }
    return false;
}

constexpr float kPositionDefault[3] = {1.25f, -0.5f, 3.0f};
constexpr float kRotationDefault[4] = {0.0f, 0.0f, 0.0f, 1.0f};
constexpr float kOneDefault[3] = {1.0f, 1.0f, 1.0f};
constexpr float kZeroDefault[3] = {0.0f, 0.0f, 0.0f};
constexpr float kColorDefault[4] = {0.23f, 0.55f, 0.95f, 1.0f};

} // namespace

void ImGUIPropertyPanel::draw()
{
    // 步骤 1：创建 Inspector 面板窗口并绘制属性搜索框。
    ImGui::Begin("Inspector");

    UI::searchField("##PropertySearch", m_search,
                    IM_ARRAYSIZE(m_search), "Search properties...");
    ImGui::Spacing();

    // 步骤 2：绘制 General 基础属性分组。
    if (UI::sectionHeader("General", UiIcon::Settings, true)
        && beginGroupTable("##GeneralTable"))
    {
        beginRow("Name", "Type: String");
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::InputText("##name", m_name, IM_ARRAYSIZE(m_name));

        beginRow("Visible", "Type: bool");
        ImGui::Checkbox("##visible", &m_visible);

        if (beginRow("Count", "Type: int",
                     m_count != 42 ? "##resetCount" : nullptr))
        {
            m_count = 42;
        }
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::InputInt("##count", &m_count);

        if (beginRow("Length", "Type: double (m)",
                     !nearlyEqual(static_cast<float>(m_length), 2.5f)
                         ? "##resetLength" : nullptr))
        {
            m_length = 2.5;
        }
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::InputDouble("##length", &m_length, 0.0, 0.0, "%.5f m");

        if (beginRow("Mode", "Type: enum",
                     m_mode != 1 ? "##resetMode" : nullptr))
        {
            m_mode = 1;
        }
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::Combo("##mode", &m_mode, "Static\0Fixed\0Dynamic\0");

        endGroupTable();
    }

    // 步骤 3：绘制 Transform 变换属性分组。
    if (UI::sectionHeader("Transform", UiIcon::Move, true)
        && beginGroupTable("##TransformTable"))
    {
        const bool positionChanged = changedArray(m_position, kPositionDefault);
        if (beginRow("Vec3: Position", "Type: Vec3",
                     positionChanged ? "##resetPosition" : nullptr))
        {
            for (int i = 0; i < 3; ++i)
            {
                m_position[i] = kPositionDefault[i];
            }
        }
        vec3Rows("Position", m_position);

        const bool rotationChanged = changedArray(m_rotation, kRotationDefault);
        if (beginRow("Vec4: Rotation", "Type: Vec4",
                     rotationChanged ? "##resetRotation" : nullptr))
        {
            for (int i = 0; i < 4; ++i)
            {
                m_rotation[i] = kRotationDefault[i];
            }
        }
        vec4Rows("Rotation", m_rotation);

        const bool scaleChanged = changedArray(m_scale, kOneDefault);
        if (beginRow("Vec3: Scale", "Type: Vec3",
                     scaleChanged ? "##resetScale" : nullptr))
        {
            for (int i = 0; i < 3; ++i)
            {
                m_scale[i] = kOneDefault[i];
            }
        }
        vec3Rows("Scale", m_scale);

        const bool matrixChanged =
            m_matrixMode != 0 || m_matrixFrame != 0
            || changedArray(m_translate, kZeroDefault)
            || changedArray(m_euler, kZeroDefault)
            || changedArray(m_matrixScale, kOneDefault);
        if (beginRow("Matrix", "Type: EMatrix4x4",
                     matrixChanged ? "##resetMatrix" : nullptr))
        {
            m_matrixMode = 0;
            m_matrixFrame = 0;
            for (int i = 0; i < 3; ++i)
            {
                m_translate[i] = 0.0f;
                m_euler[i] = 0.0f;
                m_matrixScale[i] = 1.0f;
            }
        }
        ImGui::Combo("Mode##matrixMode", &m_matrixMode,
                     "Trans+Euler\0Trans+Quat\0");
        ImGui::Combo("Frame##matrixFrame", &m_matrixFrame, "Local\0World\0");
        ImGui::TextDisabled("Translate");
        vec3Rows("Translate", m_translate);
        ImGui::TextDisabled("Rotate (Euler)");
        vec3Rows("Euler", m_euler);
        ImGui::TextDisabled("Scale");
        vec3Rows("MatrixScale", m_matrixScale);

        endGroupTable();
    }

    // 步骤 4：绘制 Appearance 外观属性分组。
    if (UI::sectionHeader("Appearance", UiIcon::Eye, true)
        && beginGroupTable("##AppearanceTable"))
    {
        const bool colorChanged = changedArray(m_color, kColorDefault);
        if (beginRow("Color", "Type: EColor",
                     colorChanged ? "##resetColor" : nullptr))
        {
            for (int i = 0; i < 4; ++i)
            {
                m_color[i] = kColorDefault[i];
            }
        }
        ImGui::ColorEdit4("##color", m_color, ImGuiColorEditFlags_NoInputs);

        beginRow("Opacity", "Type: double (read-only)", nullptr, true);
        ImGui::BeginDisabled();
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::InputDouble("##opacity", &m_opacity, 0.0, 0.0, "%.5f");
        ImGui::EndDisabled();

        endGroupTable();
    }

    // 步骤 5：绘制 Advanced 高级属性与函数按钮分组。
    if (UI::sectionHeader("Advanced", UiIcon::Ellipsis, true)
        && beginGroupTable("##AdvancedTable"))
    {
        beginRow("Action", "Type: Function button");
        if (UI::iconTextButton("##resetTransform", UiIcon::Reset,
                               "Reset Transform"))
        {
            for (int i = 0; i < 3; ++i)
            {
                m_translate[i] = 0.0f;
                m_euler[i] = 0.0f;
                m_matrixScale[i] = 1.0f;
            }
        }

        beginRow("Action", "Type: Function button");
        if (UI::iconTextButton("##rebuild", UiIcon::Redo,
                               "Rebuild Geometry", nullptr, true))
        {
        }

        endGroupTable();
    }

    // 步骤 6：结束 Inspector 面板窗口。
    ImGui::End();
}

} // namespace PluginUIImgui
