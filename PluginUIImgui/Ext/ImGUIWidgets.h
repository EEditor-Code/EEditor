// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_PLUGIN_UI_IMGUI_WIDGETS
#define H_PLUGIN_UI_IMGUI_WIDGETS

#include "ImGUIIcons.h"

namespace PluginUIImgui
{

namespace UI
{

/**Lucide 图标按钮(可 active/disabled, 带 tooltip); 图标不可用时回退文字按钮。*/
bool iconButton(const char* id, UiIcon icon, const char* tooltip,
                bool active = false, bool enabled = true,
                float fontSize = 0.0f);

/**图标 + 文本按钮(primary=true 使用强调色)。*/
bool iconTextButton(const char* id, UiIcon icon, const char* label,
                    const char* tooltip = nullptr, bool primary = false);

/**工具栏/面板内的竖向分隔线。*/
void verticalSeparator(float height = 0.0f);

/**带搜索图标与清除按钮的输入框。返回内容是否变化。*/
bool searchField(const char* id, char* buffer, int bufferSize, const char* hint);

/**属性分组头(通栏背景 + 图标 + 折叠)。*/
bool sectionHeader(const char* label, UiIcon icon, bool defaultOpen = true);

/**属性行标签(次要文字色 + tooltip + 可选 lock 图标)。*/
void rowLabel(const char* label, const char* tooltip, bool locked = false);

/**属性行标签(带类型图标前缀)。*/
void rowLabel(const char* label, const char* tooltip, bool locked,
              UiIcon typeIcon);

/**行尾重置图标按钮。*/
bool resetButton(const char* id, const char* tooltip = "Reset");

/**带图标的菜单项(shortcut 右对齐原生显示)。*/
bool menuItem(const char* label, UiIcon icon, const char* shortcut = nullptr,
              bool selected = false, bool enabled = true);

/**日志级别 Badge(彩色 pill, 固定宽度)。*/
void levelBadge(const char* level);

} // namespace UI

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_WIDGETS
