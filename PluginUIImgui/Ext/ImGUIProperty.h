// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_PLUGIN_UI_IMGUI_PROPERTY_PANEL
#define H_PLUGIN_UI_IMGUI_PROPERTY_PANEL

#include <Node/EModel.h>
#include <Node/ENodeMeta.h>

#include <map>
#include <memory>
#include <string>

namespace PluginUIImgui
{

/**属性面板：根据选中 ENode 的 meta 动态显示属性与函数。*/
class ImGUIProperty
{
public:
    ImGUIProperty() = default;
    ~ImGUIProperty();

    /**绑定要显示的模型。*/
    void setModel(const EModelPtr& model);

    void draw();

private:
    /**在调用方已 Begin 的窗口中绘制指定节点的属性(搜索框/分组/属性表)。*/
    void drawNodeBody(const ENodePtr& node);
    /**保存指定节点的属性浏览状态(滚动位置 + 各组展开状态)。*/
    void saveNodeViewState(const ENodePtr& node);
    /**恢复指定节点的属性浏览状态: 组展开状态立即生效, 滚动位置记入待应用值。*/
    void restoreNodeViewState(const ENodePtr& node);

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
    bool drawFileInfoProperty(const ENodeMetaPropertyPtr& prop);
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

    /**单个节点的属性浏览状态: 切换到其他节点前记录, 切回该节点时恢复。
     *  scrollY: Property 窗口的垂直滚动位置(浏览位置);
     *  groupExpanded: 各属性组的展开状态(组名 → 是否展开)。*/
    struct NodeViewState
    {
        float scrollY = 0.0f;
        std::map<std::string, bool> groupExpanded;
    };

    EModelPtr m_model;
    ENodePtr m_currentNode;
    char m_search[64] = {};
    char m_itemRefSearch[64] = {};
    std::map<std::string, GroupAnimState> m_groupStates;
    std::map<int, NodeViewState> m_nodeViewStates; ///< 节点 id(ENode::getId) → 浏览状态
    float m_lastScrollY = 0.0f;            ///< 上一帧 Property 窗口滚动位置(切换前保存用)
    float m_pendingRestoreScrollY = -1.0f; ///< 待应用的恢复滚动位置(<0 表示无)
    bool m_matrixRotationQuat = false; // Matrix Rotation 显示模式：false=Euler，true=Quat

    // ENodePtr 属性的 Detail 弹窗状态: 点击 Detail 后在点击处弹出独立的 ImGUIProperty。
    std::unique_ptr<ImGUIProperty> m_detailProperty; ///< 弹窗内的新属性面板实例
    ENodePtr m_detailNode;                           ///< 弹窗显示的节点(强引用保活)
    float m_detailPosX = 0.0f;                       ///< 点击 Detail 时的鼠标屏幕 x
    float m_detailPosY = 0.0f;                       ///< 点击 Detail 时的鼠标屏幕 y
};

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_PROPERTY_PANEL
