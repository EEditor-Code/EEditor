// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_PLUGIN_UI_IMGUI_HIERARCHY_PANEL
#define H_PLUGIN_UI_IMGUI_HIERARCHY_PANEL

namespace PluginUIImgui
{

/**层级树面板(静态示例数据, 仅外观)。*/
class ImGUIHierarchyPanel
{
public:
    ImGUIHierarchyPanel() = default;

    void draw();

private:
    bool isVisible(int index, const char* filter) const;
    void drawNode(int index, const char* filter);

    int m_selected = 0;
    char m_filter[128] = {};
    bool m_unfoldRequested = false;
};

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_HIERARCHY_PANEL
