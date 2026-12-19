// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_PLUGIN_UI_IMGUI_PROPERTY_PANEL
#define H_PLUGIN_UI_IMGUI_PROPERTY_PANEL

#include <Item/EModel.h>
#include <Item/EItemMeta.h>

#include <map>
#include <string>

namespace PluginUIImgui
{

/**属性面板：根据选中 EItem 的 meta 动态显示属性与函数。*/
class ImGUIPropertyPanel
{
public:
    ImGUIPropertyPanel() = default;

    /**绑定要显示的模型。*/
    void setModel(const EModelPtr& model);

    void draw();

private:
    /**按 EVariant 类型分派的属性值绘制。*/
    void drawPropertyRow(const EItemMetaPropertyPtr& prop);
    void drawPropertyValue(const EItemMetaPropertyPtr& prop);
    void drawFunctionRow(const EItemMetaFunctionPtr& fun);

    /**每种 EVariant 类型各自由独立函数负责绘制，返回是否修改了属性。*/
    bool drawIntProperty(const EItemMetaPropertyPtr& prop);
    bool drawEnumProperty(const EItemMetaPropertyPtr& prop);
    bool drawLongProperty(const EItemMetaPropertyPtr& prop);
    bool drawDoubleProperty(const EItemMetaPropertyPtr& prop);
    bool drawBoolProperty(const EItemMetaPropertyPtr& prop);
    bool drawVec2Property(const EItemMetaPropertyPtr& prop);
    bool drawVec3Property(const EItemMetaPropertyPtr& prop);
    bool drawVec4Property(const EItemMetaPropertyPtr& prop);
    bool drawColorProperty(const EItemMetaPropertyPtr& prop);
    bool drawMatrixProperty(const EItemMetaPropertyPtr& prop);
    bool drawStringProperty(const EItemMetaPropertyPtr& prop);
    bool drawIntptrProperty(const EItemMetaPropertyPtr& prop);
    bool drawItemRefProperty(const EItemMetaPropertyPtr& prop);
    bool drawVariantProperty(const EItemMetaPropertyPtr& prop);
    bool drawIntListProperty(const EItemMetaPropertyPtr& prop);
    bool drawDoubleListProperty(const EItemMetaPropertyPtr& prop);
    bool drawStringListProperty(const EItemMetaPropertyPtr& prop);
    bool drawBoolListProperty(const EItemMetaPropertyPtr& prop);

    struct GroupAnimState
    {
        bool open = true;
        float openness = 1.0f;
        float contentHeight = 0.0f;
    };

    EModelPtr m_model;
    EItemPtr m_currentItem;
    char m_search[64] = {};
    char m_itemRefSearch[64] = {};
    std::map<std::string, GroupAnimState> m_groupStates;
    bool m_matrixRotationQuat = false; // Matrix Rotation 显示模式：false=Euler，true=Quat
};

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_PROPERTY_PANEL
