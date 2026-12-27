// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_PLUGIN_UI_IMGUI_PROPERTY_PANEL
#define H_PLUGIN_UI_IMGUI_PROPERTY_PANEL

#include <Node/EModel.h>
#include <Node/ENodeMeta.h>

#include <map>
#include <string>

namespace PluginUIImgui
{

/**属性面板：根据选中 ENode 的 meta 动态显示属性与函数。*/
class ImGUIProperty
{
public:
    ImGUIProperty() = default;

    /**绑定要显示的模型。*/
    void setModel(const EModelPtr& model);

    void draw();

private:
    /**按 EVariant 类型分派的属性值绘制。*/
    void drawPropertyRow(const ENodeMetaPropertyPtr& prop);
    void drawPropertyValue(const ENodeMetaPropertyPtr& prop);
    void drawFunctionRow(const ENodeMetaFunctionPtr& fun);

    /**每种 EVariant 类型各自由独立函数负责绘制，返回是否修改了属性。*/
    bool drawIntProperty(const ENodeMetaPropertyPtr& prop);
    bool drawEnumProperty(const ENodeMetaPropertyPtr& prop);
    bool drawLongProperty(const ENodeMetaPropertyPtr& prop);
    bool drawDoubleProperty(const ENodeMetaPropertyPtr& prop);
    bool drawBoolProperty(const ENodeMetaPropertyPtr& prop);
    bool drawVec2Property(const ENodeMetaPropertyPtr& prop);
    bool drawVec3Property(const ENodeMetaPropertyPtr& prop);
    bool drawVec4Property(const ENodeMetaPropertyPtr& prop);
    bool drawColorProperty(const ENodeMetaPropertyPtr& prop);
    bool drawMatrixProperty(const ENodeMetaPropertyPtr& prop);
    bool drawStringProperty(const ENodeMetaPropertyPtr& prop);
    bool drawIntptrProperty(const ENodeMetaPropertyPtr& prop);
    bool drawNodePtrProperty(const ENodeMetaPropertyPtr& prop);
    bool drawNodeRefProperty(const ENodeMetaPropertyPtr& prop);
    bool drawVariantProperty(const ENodeMetaPropertyPtr& prop);
    bool drawIntListProperty(const ENodeMetaPropertyPtr& prop);
    bool drawDoubleListProperty(const ENodeMetaPropertyPtr& prop);
    bool drawStringListProperty(const ENodeMetaPropertyPtr& prop);
    bool drawBoolListProperty(const ENodeMetaPropertyPtr& prop);

    struct GroupAnimState
    {
        bool open = true;
        float openness = 1.0f;
        float contentHeight = 0.0f;
    };

    EModelPtr m_model;
    ENodePtr m_currentNode;
    char m_search[64] = {};
    char m_itemRefSearch[64] = {};
    std::map<std::string, GroupAnimState> m_groupStates;
    bool m_matrixRotationQuat = false; // Matrix Rotation 显示模式：false=Euler，true=Quat
};

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_PROPERTY_PANEL
