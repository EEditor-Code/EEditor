// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_PLUGIN_UI_IMGUI_TREE_PANEL
#define H_PLUGIN_UI_IMGUI_TREE_PANEL

#include <Item/EModel.h>
#include "imgui.h"

#include <vector>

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
    bool drawAddPopup();
    void scheduleAddPopup(int parentId, const ImVec2& pos);
    EItemPtr resolveAddParent() const;
    void createAddItem(const EString& typeName);
    bool isItemSelected(int itemId) const;
    void selectOnly(int itemId);
    void toggleItemSelection(int itemId);
    int lastSelectedId() const;
    void notifySelectionChanged();
    void pruneSelectionAfterDelete();
    bool isItemNameReadOnly(EItem* item) const;
    void commitRename(EItem* item);
    void cancelRename();

    enum class PendingDelete
    {
        None,
        Selected,
        SelectionWithSubItem
    };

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
    int m_renamingItemId = 0;
    char m_renameBuffer[256] = {};
    bool m_renameFocusPending = false;
    ImVec2 m_addPopupPos;
};

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_TREE_PANEL
