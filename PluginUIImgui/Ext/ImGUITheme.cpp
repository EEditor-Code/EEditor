// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "ImGUITheme.h"

#include <cmath>

namespace PluginUIImgui
{

namespace
{

float s_dpiScale = 1.0f;
bool s_linearColorSpace = false;

ImVec4 rgb(unsigned int value)
{
    return ImVec4(
        static_cast<float>((value >> 16) & 0xFF) / 255.0f,
        static_cast<float>((value >> 8) & 0xFF) / 255.0f,
        static_cast<float>(value & 0xFF) / 255.0f,
        1.0f);
}

ImVec4 rgba(unsigned int value, float alpha)
{
    ImVec4 color = rgb(value);
    color.w = alpha;
    return color;
}

ThemeColors makeColors()
{
    ThemeColors c;
    c.canvas = rgb(0x1A1A1A);
    c.panel = rgb(0x1E1E1E);
    c.panelAlt = rgb(0x252526);
    c.chrome = rgb(0x2D2D30);
    c.elevated = rgb(0x2A2A2C);
    c.input = rgb(0x1E1E1E);
    c.inputHover = rgb(0x2A2A2A);
    c.inputActive = rgb(0x333333);
    c.border = rgb(0x3C3C3C);
    c.borderStrong = rgb(0x4A4A4C);
    c.text = rgb(0xE6E6E6);
    c.textSecondary = rgb(0xA6A6A6);
    c.textDisabled = rgb(0x6E6E6E);
    c.accent = rgb(0x3794FF);
    c.accentHover = rgb(0x4DA3FF);
    c.selection = rgb(0x094771);
    c.selectionHover = rgb(0x17618F);
    c.rowHover = rgb(0x2A2D2E);
    c.button = rgb(0x333333);
    c.buttonHover = rgb(0x3F3F46);
    c.warning = rgb(0xCCA700);
    c.error = rgb(0xF14C4C);
    c.success = rgb(0x89D185);
    c.treeLine = rgb(0x3C3C3C);
    return c;
}

ThemeColors& colorsRef()
{
    static ThemeColors colors = makeColors();
    return colors;
}

/**sRGB 分量 → 线性(与 vsg::sRGB_to_linear / ImGuiStyle_sRGB_to_linear 的公式一致)。*/
float srgbChannelToLinear(float value)
{
    if (value <= 0.04045f)
    {
        return value / 12.92f;
    }
    return std::pow((value + 0.055f) / 1.055f, 2.4f);
}

ImVec4 srgbToLinear(const ImVec4& color)
{
    return ImVec4(srgbChannelToLinear(color.x),
                  srgbChannelToLinear(color.y),
                  srgbChannelToLinear(color.z),
                  color.w);
}

/**tokens() 在线性色彩空间模式下的颜色: 设计色(sRGB)逐通道线性化。*/
ThemeColors& linearColorsRef()
{
    static ThemeColors colors = []() {
        const ThemeColors& src = colorsRef();
        ThemeColors c;
        c.canvas = srgbToLinear(src.canvas);
        c.panel = srgbToLinear(src.panel);
        c.panelAlt = srgbToLinear(src.panelAlt);
        c.chrome = srgbToLinear(src.chrome);
        c.elevated = srgbToLinear(src.elevated);
        c.input = srgbToLinear(src.input);
        c.inputHover = srgbToLinear(src.inputHover);
        c.inputActive = srgbToLinear(src.inputActive);
        c.border = srgbToLinear(src.border);
        c.borderStrong = srgbToLinear(src.borderStrong);
        c.text = srgbToLinear(src.text);
        c.textSecondary = srgbToLinear(src.textSecondary);
        c.textDisabled = srgbToLinear(src.textDisabled);
        c.accent = srgbToLinear(src.accent);
        c.accentHover = srgbToLinear(src.accentHover);
        c.selection = srgbToLinear(src.selection);
        c.selectionHover = srgbToLinear(src.selectionHover);
        c.rowHover = srgbToLinear(src.rowHover);
        c.button = srgbToLinear(src.button);
        c.buttonHover = srgbToLinear(src.buttonHover);
        c.warning = srgbToLinear(src.warning);
        c.error = srgbToLinear(src.error);
        c.success = srgbToLinear(src.success);
        c.treeLine = srgbToLinear(src.treeLine);
        return c;
    }();
    return colors;
}

} // namespace

namespace ImGUITheme
{

void apply(float dpiScale)
{
    s_dpiScale = (dpiScale > 0.0f) ? dpiScale : 1.0f;

    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    const ThemeColors& c = colorsRef();

    // ---- metrics (1x base, scaled once below) ----
    style.FontSizeBase = 13.0f;
    style.WindowPadding = ImVec2(8.0f, 6.0f);
    style.FramePadding = ImVec2(6.0f, 4.0f);
    style.CellPadding = ImVec2(6.0f, 3.0f);
    style.ItemSpacing = ImVec2(8.0f, 4.0f);
    style.ItemInnerSpacing = ImVec2(4.0f, 4.0f);
    style.IndentSpacing = 16.0f;
    style.ScrollbarSize = 10.0f;
    style.GrabMinSize = 8.0f;

    style.WindowRounding = 6.0f;
    style.ChildRounding = 4.0f;
    style.FrameRounding = 4.0f;
    style.PopupRounding = 6.0f;
    style.ScrollbarRounding = 5.0f;
    style.GrabRounding = 4.0f;
    style.TabRounding = 4.0f;

    style.WindowBorderSize = 1.0f;
    style.ChildBorderSize = 1.0f;
    style.PopupBorderSize = 1.0f;
    style.FrameBorderSize = 1.0f;
    style.TabBarBorderSize = 1.0f;
    style.TabBarOverlineSize = 2.0f;
    style.DockingSeparatorSize = 4.0f;

    style.WindowTitleAlign = ImVec2(0.0f, 0.5f);
    style.ButtonTextAlign = ImVec2(0.5f, 0.5f);
    style.DisabledAlpha = 0.45f;
    style.HoverDelayShort = 0.15f;
    style.HoverDelayNormal = 0.35f;

    style.TreeLinesFlags = ImGuiTreeNodeFlags_DrawLinesFull;
    style.TreeLinesSize = 1.0f;
    style.TreeLinesRounding = 0.0f;
    style.SeparatorSize = 1.0f;

    // ---- colors ----
    ImVec4* col = style.Colors;
    col[ImGuiCol_Text] = c.text;
    col[ImGuiCol_TextDisabled] = c.textDisabled;
    col[ImGuiCol_WindowBg] = c.panelAlt;
    col[ImGuiCol_ChildBg] = c.panel;
    col[ImGuiCol_PopupBg] = c.panel;
    col[ImGuiCol_Border] = c.border;
    col[ImGuiCol_BorderShadow] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    col[ImGuiCol_FrameBg] = c.input;
    col[ImGuiCol_FrameBgHovered] = c.inputHover;
    col[ImGuiCol_FrameBgActive] = c.inputActive;
    col[ImGuiCol_TitleBg] = c.panelAlt;
    col[ImGuiCol_TitleBgActive] = c.panelAlt;
    col[ImGuiCol_TitleBgCollapsed] = c.panelAlt;
    col[ImGuiCol_MenuBarBg] = c.chrome;
    col[ImGuiCol_ScrollbarBg] = c.canvas;
    col[ImGuiCol_ScrollbarGrab] = c.border;
    col[ImGuiCol_ScrollbarGrabHovered] = c.borderStrong;
    col[ImGuiCol_ScrollbarGrabActive] = c.buttonHover;
    col[ImGuiCol_CheckMark] = c.accent;
    col[ImGuiCol_SliderGrab] = c.accent;
    col[ImGuiCol_SliderGrabActive] = c.accentHover;
    col[ImGuiCol_Button] = c.button;
    col[ImGuiCol_ButtonHovered] = c.buttonHover;
    col[ImGuiCol_ButtonActive] = c.rowHover;
    col[ImGuiCol_Header] = c.selection;
    // 菜单/选择项悬停使用更明显的灰色高亮(与 #1E1E1E 弹出层拉开对比)。
    col[ImGuiCol_HeaderHovered] = c.buttonHover;
    col[ImGuiCol_HeaderActive] = c.buttonHover;
    col[ImGuiCol_Separator] = c.border;
    col[ImGuiCol_SeparatorHovered] = c.accentHover;
    col[ImGuiCol_SeparatorActive] = c.accent;
    col[ImGuiCol_ResizeGrip] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    col[ImGuiCol_ResizeGripHovered] = c.accentHover;
    col[ImGuiCol_ResizeGripActive] = c.accent;
    col[ImGuiCol_Tab] = c.chrome;
    col[ImGuiCol_TabHovered] = c.buttonHover;
    col[ImGuiCol_TabSelected] = c.panel;
    col[ImGuiCol_TabSelectedOverline] = c.accent;
    col[ImGuiCol_TabDimmed] = c.chrome;
    col[ImGuiCol_TabDimmedSelected] = c.panelAlt;
    col[ImGuiCol_TabDimmedSelectedOverline] = c.borderStrong;
    col[ImGuiCol_DockingPreview] = withAlpha(c.accent, 0.35f);
    col[ImGuiCol_DockingEmptyBg] = c.canvas;
    col[ImGuiCol_TextSelectedBg] = rgb(0x264F78);
    col[ImGuiCol_DragDropTarget] = c.accent;
    col[ImGuiCol_NavCursor] = c.accent;
    col[ImGuiCol_NavWindowingHighlight] = withAlpha(c.accent, 0.7f);
    col[ImGuiCol_NavWindowingDimBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.35f);
    col[ImGuiCol_ModalWindowDimBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.4f);
    col[ImGuiCol_TableHeaderBg] = c.chrome;
    col[ImGuiCol_TableBorderStrong] = c.borderStrong;
    col[ImGuiCol_TableBorderLight] = c.border;
    col[ImGuiCol_TableRowBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    col[ImGuiCol_TableRowBgAlt] = ImVec4(1.0f, 1.0f, 1.0f, 0.02f);
    col[ImGuiCol_TreeLines] = c.treeLine;

    style.ScaleAllSizes(s_dpiScale);
    style.FontScaleMain = s_dpiScale;
}

float dp(float value)
{
    return value * s_dpiScale;
}

float dpiScale()
{
    return s_dpiScale;
}

const ThemeColors& tokens()
{
    return s_linearColorSpace ? linearColorsRef() : colorsRef();
}

void setLinearColorSpace(bool enabled)
{
    s_linearColorSpace = enabled;
}

bool isLinearColorSpace()
{
    return s_linearColorSpace;
}

ImU32 u32(const ImVec4& color)
{
    return ImGui::GetColorU32(color);
}

ImVec4 withAlpha(const ImVec4& color, float alpha)
{
    ImVec4 result = color;
    result.w = alpha;
    return result;
}

} // namespace ImGUITheme

} // namespace PluginUIImgui
