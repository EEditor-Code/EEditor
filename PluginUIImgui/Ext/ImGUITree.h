// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_PLUGIN_UI_IMGUI_TREE_PANEL
#define H_PLUGIN_UI_IMGUI_TREE_PANEL

#include <Node/EModel.h>
#include "imgui.h"

#include <vector>

namespace PluginUIImgui
{

/**层级树面板：遍历绑定的 EModel 对象树绘制层级结构。*/
class ImGUITree
{
public:
    ImGUITree() = default;

    /**绑定要显示的模型。*/
    void setModel(const EModelPtr& model);

    void draw();

private:
    bool isVisible(ENode* item, const char* filter) const;
    void drawNode(ENode* item, const char* filter);
    bool drawAddPopup();
    void scheduleAddPopup(int parentId, const ImVec2& pos);
    ENodePtr resolveAddParent() const;
    void createAddNode(const EString& typeName);
    bool isNodeSelected(int itemId) const;
    void selectOnly(int itemId);
    void toggleNodeSelection(int itemId);
    int lastSelectedId() const;
    void notifySelectionChanged();
    void pruneSelectionAfterDelete();
    bool isNodeNameReadOnly(ENode* item) const;
    void commitRename(ENode* item);
    void cancelRename();

    enum class PendingDelete
    {
        None,
        Selected,
        SelectionWithSubNodes
    };

    /**登记待执行的删除请求(工具栏/右键共用), 由 draw 末尾统一延迟执行。*/
    void requestDelete(PendingDelete mode);
    /**统一执行已登记的删除请求并清理选择集。*/
    void processPendingDelete();

    EModelPtr m_model;
    std::vector<int> m_selectedIds;
    int m_addParentId = 0;
    int m_forceOpenId = 0;
    char m_filter[128] = {};
    char m_addSearch[64] = {};
    bool m_pendingAddPopupOpen = false;
    PendingDelete m_pendingDelete = PendingDelete::None;
    int m_pendingClickCollapseId = 0;
    int m_pendingReparentTargetId = 0;
    int m_renamingNodeId = 0;
    char m_renameBuffer[256] = {};
    bool m_renameFocusPending = false;
    ImVec2 m_addPopupPos;
};

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_TREE_PANEL
