// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_PLUGIN_UI_IMGUI_EDITOR_LAYOUT
#define H_PLUGIN_UI_IMGUI_EDITOR_LAYOUT

#include "ImGUIHierarchyPanel.h"
#include "ImGUILogPanel.h"
#include "ImGUIPropertyPanel.h"

namespace PluginUIImgui
{

/**主区域 DockSpace 与三个示例面板的布局(静态外观原型)。*/
class ImGUIEditorLayout
{
public:
    ImGUIEditorLayout() = default;

    void draw();

private:
    ImGUIHierarchyPanel m_hierarchy;
    ImGUIPropertyPanel m_property;
    ImGUILogPanel m_log;
};

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_EDITOR_LAYOUT
