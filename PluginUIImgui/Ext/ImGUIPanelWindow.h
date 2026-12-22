// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_PLUGIN_UI_IMGUI_PANEL_WINDOW
#define H_PLUGIN_UI_IMGUI_PANEL_WINDOW

#include "imgui.h"
#include "imgui_internal.h" // ImGuiDockNodeFlags_NoWindowMenuButton: 内部标志

namespace PluginUIImgui
{

/**为下一个 Begin 的面板窗口设置窗口类：去掉 dock tab 栏左侧的菜单箭头。
 *  该箭头在单 tab 节点下只有 "Hide tab bar" 一项，隐藏后 tab 栏极难恢复，
 *  面板显隐统一改由 Windows 菜单控制。*/
inline void setPanelWindowClass()
{
    ImGuiWindowClass windowClass;
    windowClass.DockNodeFlagsOverrideSet = ImGuiDockNodeFlags_NoWindowMenuButton;
    ImGui::SetNextWindowClass(&windowClass);
}

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_PANEL_WINDOW
