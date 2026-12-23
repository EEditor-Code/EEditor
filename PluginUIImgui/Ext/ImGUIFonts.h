// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_PLUGIN_UI_IMGUI_FONTS
#define H_PLUGIN_UI_IMGUI_FONTS

#include "imgui.h"

namespace PluginUIImgui
{

namespace ImGUIFonts
{

/**加载内嵌字体(Roboto Regular 13 + Lucide 14 合并 + JetBrains Mono 12)，
 *  Windows 端另并入系统中文回退字体(见 ImGUIFonts.cpp)。
 *  须在 ImGui context 创建后、首帧之前调用。*/
bool load();

/**图标字形是否可用(字体加载失败时控件回退为文字)。*/
bool hasIcons();

/**日志/等宽文本字体(可能为空)。*/
ImFont* monoFont();

/**树节点专用字体: 图标字形整体下移, 与文字基线平齐(可能为空)。*/
ImFont* treeFont();

} // namespace ImGUIFonts

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_FONTS
