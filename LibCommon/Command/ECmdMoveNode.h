// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef E_CMD_MOVE_NODE_H
#define E_CMD_MOVE_NODE_H

#include <Command/ECmd.h>
#include <Node/ENode.h>

#include <vector>

class ECmdMoveNode;
/**ECmdMoveNode 的引用计数智能指针。*/
typedef ESmartPtr<ECmdMoveNode> ECmdMoveNodePtr;

/**移动树节点命令: 把节点从原父节点移动到新父节点的指定下标。
 * 支持多选批量: 多条目在一次 undo/redo 中一起恢复/重做。*/
class COMMON_DLL ECmdMoveNode : public ECmd
{
public:
    /**单条移动条目: 记录节点、原父/新父及两端下标。*/
    struct Entry
    {
        ENodePtr node;       ///< 被移动的节点(强引用, 子树随其保活)
        ENodePtr oldParent;  ///< 移动前父节点
        int oldIndex = -1;   ///< 移动前在 oldParent 中的下标(实际移除时刻)
        ENodePtr newParent;  ///< 移动后父节点
        int newIndex = -1;   ///< 移动后在 newParent 中的下标(实际挂入时刻)
    };

    ECmdMoveNode();
    ECmdMoveNode(const ENodePtr& node, const ENodePtr& newParent,
                 int newIndex = -1);
    explicit ECmdMoveNode(std::vector<Entry> entries);
    virtual ~ECmdMoveNode();

    /**撤销: 按条目逆序把节点从新父节点移回原父节点原下标。*/
    void undo() override;
    /**重做: 按条目顺序把节点从原父节点移到新父节点指定下标。*/
    void redo() override;

    EString getDescription() const override;

protected:
    std::vector<Entry> m_entries; ///< 按实际移动顺序记录的多条条目
};

#endif // E_CMD_MOVE_NODE_H
