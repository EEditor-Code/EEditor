// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "ImGUIWidgets.h"

#include "ImGUIFonts.h"
#include "ImGUITheme.h"

#include "imgui.h"

#include <cfloat>
#include <cstdio>
#include <cstring>

namespace PluginUIImgui
{

namespace UI
{

using namespace ImGUITheme;

// 仅取首码点：图标均为 BMP 内单字形（Latin/PUA）。
ImWchar firstCodepoint(const char* text)
{
    const unsigned char* s = reinterpret_cast<const unsigned char*>(text);
    if (s[0] < 0x80)
    {
        return s[0];
    }
    if ((s[0] & 0xE0) == 0xC0)
    {
        return static_cast<ImWchar>(((s[0] & 0x1F) << 6) | (s[1] & 0x3F));
    }
    if ((s[0] & 0xF0) == 0xE0)
    {
        return static_cast<ImWchar>(((s[0] & 0x0F) << 12)
                                    | ((s[1] & 0x3F) << 6) | (s[2] & 0x3F));
    }
    return 0;
}

bool iconButton(const char* id, UiIcon icon, const char* tooltip,
                bool active, bool enabled, float fontSize)
{
    ImGui::PushID(id);
    if (!ImGUIFonts::hasIcons())
    {
        if (!enabled)
        {
            ImGui::BeginDisabled();
        }
        const bool clicked = ImGui::Button(tooltip != nullptr ? tooltip : "?");
        if (!enabled)
        {
            ImGui::EndDisabled();
        }
        if (tooltip != nullptr)
        {
            ImGui::SetItemTooltip("%s", tooltip);
        }
        ImGui::PopID();
        return clicked;
    }

    if (!enabled)
    {
        ImGui::BeginDisabled();
    }
    if (fontSize > 0.0f)
    {
        ImGui::PushFont(nullptr, fontSize);
    }
    // 选中为蓝色，鼠标经过为灰色系(沿用全局按钮悬停色)。
    if (active)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, tokens().selection);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, tokens().selection);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, tokens().selection);
    }

    const char* glyph = uiIcon(icon);
    const float iconSize = ImGui::GetFontSize();
    const ImVec2 advance = ImGui::CalcTextSize(glyph);
    const ImVec2 framePad = ImGui::GetStyle().FramePadding;
    const bool clicked = ImGui::Button("##glyph",
        ImVec2(advance.x + framePad.x * 2.0f, iconSize + framePad.y * 2.0f));

    // Lucide 字形无降部，按行盒居中会整体偏上；改为按墨迹包围盒居中。
    const ImVec2 rectMin = ImGui::GetItemRectMin();
    const ImVec2 rectMax = ImGui::GetItemRectMax();
    ImFontBaked* baked = ImGui::GetFontBaked();
    const ImFontGlyph* glyphInfo = baked != nullptr
        ? baked->FindGlyph(firstCodepoint(glyph)) : nullptr;
    float textX = 0.0f;
    float textY = 0.0f;
    if (glyphInfo != nullptr)
    {
        textX = (rectMin.x + rectMax.x - (glyphInfo->X0 + glyphInfo->X1)) * 0.5f;
        textY = (rectMin.y + rectMax.y - (glyphInfo->Y0 + glyphInfo->Y1)) * 0.5f;
    }
    else
    {
        textX = (rectMin.x + rectMax.x - advance.x) * 0.5f;
        textY = (rectMin.y + rectMax.y - advance.y) * 0.5f;
    }
    const ImU32 textColor = ImGui::GetColorU32(
        active ? ImVec4(1.0f, 1.0f, 1.0f, 1.0f)
               : ImGui::GetStyleColorVec4(ImGuiCol_Text));
    ImGui::GetWindowDrawList()->AddText(
        ImGui::GetFont(), iconSize, ImVec2(textX, textY), textColor, glyph);

    if (active)
    {
        ImGui::PopStyleColor(3);
    }
    if (fontSize > 0.0f)
    {
        ImGui::PopFont();
    }
    if (!enabled)
    {
        ImGui::EndDisabled();
    }
    if (tooltip != nullptr)
    {
        ImGui::SetItemTooltip("%s", tooltip);
    }
    ImGui::PopID();
    return clicked;
}

bool iconTextButton(const char* id, UiIcon icon, const char* label,
                    const char* tooltip, bool primary)
{
    char text[256];
    if (ImGUIFonts::hasIcons())
    {
        std::snprintf(text, sizeof(text), "%s  %s", uiIcon(icon), label);
    }
    else
    {
        std::snprintf(text, sizeof(text), "%s", label);
    }

    ImGui::PushID(id);
    if (primary)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, tokens().accent);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, tokens().accentHover);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, tokens().selection);
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    }
    const bool clicked = ImGui::Button(text, ImVec2(-FLT_MIN, 0.0f));
    if (primary)
    {
        ImGui::PopStyleColor(4);
    }
    if (tooltip != nullptr)
    {
        ImGui::SetItemTooltip("%s", tooltip);
    }
    ImGui::PopID();
    return clicked;
}

void verticalSeparator(float height)
{
    ImGui::SameLine(0.0f, dp(6.0f));
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const float lineHeight = (height > 0.0f) ? height : ImGui::GetFrameHeight();
    ImGui::Dummy(ImVec2(dp(1.0f), lineHeight));
    ImGui::GetWindowDrawList()->AddLine(
        ImVec2(pos.x, pos.y + dp(2.0f)),
        ImVec2(pos.x, pos.y + lineHeight - dp(2.0f)),
        u32(tokens().border), 1.0f);
    ImGui::SameLine(0.0f, dp(6.0f));
}

bool searchField(const char* id, char* buffer, int bufferSize, const char* hint)
{
    const ImGuiStyle& style = ImGui::GetStyle();
    const float horizontalPadding = dp(24.0f);

    ImGui::PushID(id);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(horizontalPadding, style.FramePadding.y));
    ImGui::SetNextItemWidth(-FLT_MIN);
    bool changed = ImGui::InputTextWithHint(
        "##input", hint, buffer, static_cast<size_t>(bufferSize));
    ImGui::PopStyleVar();

    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();
    const ImVec2 restore = ImGui::GetCursorScreenPos();
    ImDrawList* drawList = ImGui::GetWindowDrawList();

    const bool hasIcons = ImGUIFonts::hasIcons();
    if (hasIcons)
    {
        const char* searchGlyph = uiIcon(UiIcon::Search);
        const ImVec2 glyphSize = ImGui::CalcTextSize(searchGlyph);
        const ImVec2 glyphPos(min.x + dp(6.0f),
                              min.y + (max.y - min.y - glyphSize.y) * 0.5f);
        drawList->AddText(glyphPos, u32(tokens().textSecondary), searchGlyph);
    }

    if (buffer[0] != '\0')
    {
        const float buttonSize = dp(16.0f);
        ImGui::SetCursorScreenPos(ImVec2(
            max.x - buttonSize - dp(4.0f),
            min.y + (max.y - min.y - buttonSize) * 0.5f));
        ImGui::InvisibleButton("##clear", ImVec2(buttonSize, buttonSize));
        if (ImGui::IsItemHovered())
        {
            drawList->AddRectFilled(
                ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                u32(tokens().inputHover), dp(3.0f));
        }
        if (ImGui::IsItemClicked())
        {
            buffer[0] = '\0';
            changed = true;
        }
        if (hasIcons)
        {
            const char* closeGlyph = uiIcon(UiIcon::Close);
            const ImVec2 glyphSize = ImGui::CalcTextSize(closeGlyph);
            drawList->AddText(
                ImVec2(ImGui::GetItemRectMin().x
                           + (buttonSize - glyphSize.x) * 0.5f,
                       ImGui::GetItemRectMin().y
                           + (buttonSize - glyphSize.y) * 0.5f),
                u32(tokens().textSecondary), closeGlyph);
        }
    }

    ImGui::SetCursorScreenPos(restore);
    ImGui::PopID();
    return changed;
}

bool sectionHeader(const char* label, UiIcon icon, bool defaultOpen)
{
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const float width = ImGui::GetContentRegionAvail().x;
    const float height = ImGui::GetFrameHeight();
    ImGui::GetWindowDrawList()->AddRectFilled(
        pos, ImVec2(pos.x + width, pos.y + height),
        u32(tokens().chrome), dp(3.0f));

    char text[256];
    if (ImGUIFonts::hasIcons())
    {
        std::snprintf(text, sizeof(text), "%s   %s", uiIcon(icon), label);
    }
    else
    {
        std::snprintf(text, sizeof(text), "%s", label);
    }

    ImGui::PushStyleColor(ImGuiCol_Header, tokens().chrome);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, tokens().rowHover);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, tokens().chrome);
    ImGui::SetNextItemOpen(defaultOpen, ImGuiCond_FirstUseEver);
    const bool open = ImGui::CollapsingHeader(
        text, ImGuiTreeNodeFlags_SpanAvailWidth);
    ImGui::PopStyleColor(3);
    return open;
}

void rowLabelImpl(const char* label, const char* tooltip, bool locked,
                  bool hasTypeIcon, UiIcon typeIcon)
{
    const ImVec2 startPos = ImGui::GetCursorScreenPos();
    const float availWidth = ImGui::GetContentRegionAvail().x;
    const float rowHeight = ImGui::GetFrameHeight();
    ImGui::AlignTextToFramePadding();
    if (hasTypeIcon && ImGUIFonts::hasIcons())
    {
        ImGui::PushStyleColor(ImGuiCol_Text, tokens().textDisabled);
        ImGui::TextUnformatted(uiIcon(typeIcon));
        ImGui::PopStyleColor();
        ImGui::SameLine(0.0f, dp(4.0f));
    }
    ImGui::PushStyleColor(ImGuiCol_Text, tokens().textSecondary);
    ImGui::TextUnformatted(label);
    ImGui::PopStyleColor();
    if (locked && ImGUIFonts::hasIcons())
    {
        ImGui::SameLine(0.0f, dp(4.0f));
        ImGui::PushStyleColor(ImGuiCol_Text, tokens().textDisabled);
        ImGui::TextUnformatted(uiIcon(UiIcon::Lock));
        ImGui::PopStyleColor();
    }
    if (tooltip != nullptr)
    {
        // 整个名称单元格作为 hover 区域，悬停显示属性/函数说明。
        ImGui::SetCursorScreenPos(startPos);
        ImGui::InvisibleButton("##rowLabelArea",
            ImVec2(availWidth > 1.0f ? availWidth : 1.0f, rowHeight));
        ImGui::SetItemTooltip("%s", tooltip);
    }
}

void rowLabel(const char* label, const char* tooltip, bool locked)
{
    rowLabelImpl(label, tooltip, locked, false, UiIcon::Info);
}

void rowLabel(const char* label, const char* tooltip, bool locked,
              UiIcon typeIcon)
{
    rowLabelImpl(label, tooltip, locked, true, typeIcon);
}

bool resetButton(const char* id, const char* tooltip)
{
    return iconButton(id, UiIcon::Reset, tooltip, false, true, 12.0f);
}

bool menuItem(const char* label, UiIcon icon, const char* shortcut,
              bool selected, bool enabled)
{
    char text[256];
    if (ImGUIFonts::hasIcons())
    {
        std::snprintf(text, sizeof(text), "%s   %s", uiIcon(icon), label);
    }
    else
    {
        std::snprintf(text, sizeof(text), "%s", label);
    }
    // 选中项悬停用醒目蓝色，普通项悬停用更明显的灰色高亮。
    const ImVec4 hoverColor = selected
        ? tokens().selectionHover : tokens().buttonHover;
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, hoverColor);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, hoverColor);
    const bool pressed = ImGui::MenuItem(text, shortcut, selected, enabled);
    ImGui::PopStyleColor(2);
    return pressed;
}

void levelBadge(const char* level)
{
    ImVec4 textColor = tokens().text;
    ImVec4 bgColor = tokens().chrome;
    if (std::strcmp(level, "DEBUG") == 0)
    {
        textColor = tokens().textSecondary;
        bgColor = tokens().elevated;
    }
    else if (std::strcmp(level, "WARN") == 0)
    {
        textColor = tokens().warning;
        bgColor = ImVec4(0.227f, 0.192f, 0.110f, 1.0f);
    }
    else if (std::strcmp(level, "ERROR") == 0)
    {
        textColor = tokens().error;
        bgColor = ImVec4(0.227f, 0.125f, 0.125f, 1.0f);
    }
    else if (std::strcmp(level, "FATAL") == 0)
    {
        textColor = ImVec4(1.0f, 0.42f, 0.42f, 1.0f);
        bgColor = ImVec4(0.353f, 0.102f, 0.102f, 1.0f);
    }

    const float height = ImGui::GetFontSize() + dp(2.0f);
    const float width = dp(52.0f);
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    drawList->AddRectFilled(pos, ImVec2(pos.x + width, pos.y + height),
                            u32(bgColor), dp(3.0f));
    const ImVec2 textSize = ImGui::CalcTextSize(level);
    drawList->AddText(
        ImVec2(pos.x + (width - textSize.x) * 0.5f,
               pos.y + (height - textSize.y) * 0.5f),
        u32(textColor), level);
    ImGui::Dummy(ImVec2(width, height));
}

} // namespace UI

} // namespace PluginUIImgui
