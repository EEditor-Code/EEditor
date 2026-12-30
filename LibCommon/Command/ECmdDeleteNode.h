// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef E_CMD_DELETE_NODE_H
#define E_CMD_DELETE_NODE_H

#include <Command/ECmd.h>
#include <Node/ENode.h>

#include <vector>

class ECmdDeleteNode;
/**ECmdDeleteNode 的引用计数智能指针。*/
typedef ESmartPtr<ECmdDeleteNode> ECmdDeleteNodePtr;

/**删除节点命令(浅删): 删除节点本身, 直接子节点按原顺序提升到父节点原位置。
 * 支持多选批量: 多条目在一次 undo/redo 中一起恢复/删除。*/
class COMMON_DLL ECmdDeleteNode : public ECmd
{
public:
    /**单条删除条目: 记录删除前父节点/节点/下标与直接子节点快照。*/
    struct Entry
    {
        ENodePtr parent;                 ///< 删除前父节点
        ENodePtr node;                   ///< 被删除的节点
        int index = -1;                  ///< 删除前在 parent 中的下标
        std::vector<ENodePtr> children;  ///< 删除前 node 的直接子节点(按原顺序)
    };

    ECmdDeleteNode();
    ECmdDeleteNode(const ENodePtr& parent, const ENodePtr& node, int index = -1);
    explicit ECmdDeleteNode(std::vector<Entry> entries);
    virtual ~ECmdDeleteNode();

    /**撤销: 按条目逆序把节点插回原下标, 并把被提升的子节点移回节点下。*/
    void undo() override;
    /**重做: 按条目顺序把直接子节点提升到父节点原位置后移除节点本身。*/
    void redo() override;

    EString getDescription() const override;

protected:
    std::vector<Entry> m_entries; ///< 按实际删除顺序记录的多条条目
};

#endif // E_CMD_DELETE_NODE_H
