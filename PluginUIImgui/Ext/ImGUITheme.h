// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_PLUGIN_UI_IMGUI_THEME
#define H_PLUGIN_UI_IMGUI_THEME

#include "imgui.h"

namespace PluginUIImgui
{

/**编辑器主题的颜色 token（深色编辑器风：VS Code / JetBrains 中性灰 + 蓝强调）。*/
struct ThemeColors
{
    ImVec4 canvas;        // #1A1A1A 中央空区/Dock 空节点/滚动条轨道
    ImVec4 panel;         // #1E1E1E 编辑区/子窗口
    ImVec4 panelAlt;      // #252526 停靠面板
    ImVec4 chrome;        // #2D2D30 菜单栏/Tab/表头/分组条
    ImVec4 elevated;      // #2A2A2C 弹层/Tooltip
    ImVec4 input;         // #1E1E1E 输入框
    ImVec4 inputHover;    // #2A2A2A
    ImVec4 inputActive;   // #333333
    ImVec4 border;        // #3C3C3C
    ImVec4 borderStrong;  // #4A4A4C
    ImVec4 text;          // #E6E6E6
    ImVec4 textSecondary; // #A6A6A6
    ImVec4 textDisabled;  // #6E6E6E
    ImVec4 accent;        // #3794FF
    ImVec4 accentHover;   // #4DA3FF
    ImVec4 selection;     // #094771 选中背景(深蓝)
    ImVec4 selectionHover;// #17618F 悬停背景(浅一档蓝)
    ImVec4 rowHover;      // #2A2D2E
    ImVec4 button;        // #333333
    ImVec4 buttonHover;   // #3F3F46
    ImVec4 warning;       // #CCA700
    ImVec4 error;         // #F14C4C
    ImVec4 success;       // #89D185
    ImVec4 treeLine;      // #3C3C3C
};

namespace ImGUITheme
{

/**应用编辑器主题与度量(仅初始化时调用一次)。base 值在内部统一乘以 dpiScale。*/
void apply(float dpiScale);

/**把 1x 设计像素换算为当前 DPI 像素(用于 PushStyleVar/窗口尺寸)。*/
float dp(float value);

/**当前 UI 缩放。*/
float dpiScale();

/**颜色 token。
 *  默认返回设计色(sRGB 数值)。线性色彩空间模式(见 setLinearColorSpace)下返回逐通道
 *  线性化后的颜色, 供 sRGB 渲染目标下 PushStyleColor/drawlist 与 style.Colors 同空间使用。*/
const ThemeColors& tokens();

/**设置 tokens() 的色彩空间(默认 false = sRGB 原始设计值)。
 *  Windows 端宿主经 vsg 渲染, 渲染目标为 sRGB: vsgImGui::RenderImGui 初始化时会把
 *  style.Colors 整体做一次 sRGB→线性转换; 若手动 PushStyleColor / drawlist 仍用 sRGB
 *  原始 token 值, 会被渲染管线当作线性值再编码一次 → 明显发灰变亮(菜单项悬停、对话框
 *  子窗口底色、图标着色等全中招)。置 true 后 tokens() 返回线性色, 与 style.Colors 同空间,
 *  渲染结果恢复设计配色。Windows 宿主在 initialize() 里调用; Web(OpenGL3)端保持默认。*/
void setLinearColorSpace(bool enabled);
bool isLinearColorSpace();

/**ImVec4 -> ImU32。*/
ImU32 u32(const ImVec4& color);

/**带透明度副本。*/
ImVec4 withAlpha(const ImVec4& color, float alpha);

} // namespace ImGUITheme

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_THEME
