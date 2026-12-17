// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_PLUGIN_UI_IMGUI_TREE_PANEL
#define H_PLUGIN_UI_IMGUI_TREE_PANEL

#include <Item/EModel.h>

namespace PluginUIImgui
{

/**层级树面板：遍历绑定的 EModel 对象树绘制层级结构。*/
class ImGUITreePanel
{
public:
    ImGUITreePanel() = default;

    /**绑定要显示的模型。*/
    void setModel(const EModelPtr& model);

    void draw();

private:
    bool isVisible(EItem* item, const char* filter) const;
    void drawNode(EItem* item, const char* filter);

    EModelPtr m_model;
    int m_selectedId = 0;
    char m_filter[128] = {};
    bool m_unfoldRequested = false;
};

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_TREE_PANEL
