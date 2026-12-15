// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_PLUGIN_UI_IMGUI_PROPERTY_PANEL
#define H_PLUGIN_UI_IMGUI_PROPERTY_PANEL

namespace PluginUIImgui
{

/**属性面板(静态示例数据, 仅外观)。*/
class ImGUIPropertyPanel
{
public:
    ImGUIPropertyPanel() = default;

    void draw();

private:
    char m_search[64] = {};

    char m_name[64] = "Assembly Node";
    bool m_visible = true;
    int m_count = 42;
    double m_length = 2.50000;
    int m_mode = 1;
    float m_position[3] = {1.250f, -0.500f, 3.000f};
    float m_rotation[4] = {0.000f, 0.000f, 0.000f, 1.000f};
    float m_scale[3] = {1.000f, 1.000f, 1.000f};
    int m_matrixMode = 0;
    int m_matrixFrame = 0;
    float m_translate[3] = {0.000f, 0.000f, 0.000f};
    float m_euler[3] = {0.000f, 0.000f, 0.000f};
    float m_matrixScale[3] = {1.000f, 1.000f, 1.000f};
    float m_color[4] = {0.230f, 0.550f, 0.950f, 1.000f};
    double m_opacity = 1.00000;
};

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_PROPERTY_PANEL
