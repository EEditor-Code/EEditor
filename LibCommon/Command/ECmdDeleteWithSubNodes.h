// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef E_CMD_DELETE_WITH_SUB_NODES_H
#define E_CMD_DELETE_WITH_SUB_NODES_H

#include <Command/ECmd.h>
#include <Node/ENode.h>

#include <vector>

class ECmdDeleteWithSubNodes;
/**ECmdDeleteWithSubNodes 的引用计数智能指针。*/
typedef ESmartPtr<ECmdDeleteWithSubNodes> ECmdDeleteWithSubNodesPtr;

/**删除节点及子树命令(深删): 删除节点及其整棵子树; 支持多选批量(一次 undo/redo
 * 一起恢复/删除全部条目)。*/
class COMMON_DLL ECmdDeleteWithSubNodes : public ECmd
{
public:
    /**单条删除条目: 记录删除前父节点/节点/下标。*/
    struct Entry
    {
        ENodePtr parent; ///< 删除前父节点
        ENodePtr node;   ///< 被删除的节点(整棵子树随其强引用保活)
        int index = -1;  ///< 删除前在 parent 中的下标
    };

    ECmdDeleteWithSubNodes();
    ECmdDeleteWithSubNodes(const ENodePtr& parent, const ENodePtr& node,
                           int index = -1);
    explicit ECmdDeleteWithSubNodes(std::vector<Entry> entries);
    virtual ~ECmdDeleteWithSubNodes();

    /**撤销: 按条目逆序把节点(连同子树)按记录下标插回父节点。*/
    void undo() override;
    /**重做: 按条目顺序把节点从父节点移除; 无其他父节点时递归解除子树 model 绑定。*/
    void redo() override;

    EString getDescription() const override;

protected:
    std::vector<Entry> m_entries; ///< 按实际删除顺序记录的多条条目
};

#endif // E_CMD_DELETE_WITH_SUB_NODES_H
