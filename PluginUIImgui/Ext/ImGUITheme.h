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

/**颜色 token。*/
const ThemeColors& tokens();

/**ImVec4 -> ImU32。*/
ImU32 u32(const ImVec4& color);

/**带透明度副本。*/
ImVec4 withAlpha(const ImVec4& color, float alpha);

} // namespace ImGUITheme

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_THEME
