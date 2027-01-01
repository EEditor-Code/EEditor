// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef E_CMD_COPY_WITH_SUB_NODES_H
#define E_CMD_COPY_WITH_SUB_NODES_H

#include <Command/ECmd.h>
#include <Node/ENode.h>

#include <vector>

class ECmdCopyWithSubNodes;
/**ECmdCopyWithSubNodes 的引用计数智能指针。*/
typedef ESmartPtr<ECmdCopyWithSubNodes> ECmdCopyWithSubNodesPtr;

/**复制节点及子树命令: 记录已创建并插入父节点的整棵子树副本根及其插入下标;
 * undo 移除整棵副本子树, redo 按原下标插回(自动递归绑定 model)。
 * 支持多选批量(一次 undo/redo 处理全部副本子树)。*/
class COMMON_DLL ECmdCopyWithSubNodes : public ECmd
{
public:
    /**单条复制条目: 记录副本所属父节点、子树副本根节点与插入下标。*/
    struct Entry
    {
        ENodePtr parent;  ///< 副本子树插入的父节点
        ENodePtr node;    ///< 复制出的子树副本根节点(强引用保活整棵子树)
        int index = -1;   ///< 副本根节点在 parent 中的下标
    };

    ECmdCopyWithSubNodes();
    ECmdCopyWithSubNodes(const ENodePtr& parent, const ENodePtr& node,
                         int index = -1);
    explicit ECmdCopyWithSubNodes(std::vector<Entry> entries);
    virtual ~ECmdCopyWithSubNodes();

    /**撤销: 按条目逆序把副本子树从父节点移除, 无其他父时递归解除子树 model 绑定。*/
    void undo() override;
    /**重做: 按条目顺序把副本子树按原下标插回父节点(insertChild 自动递归绑定 model)。*/
    void redo() override;

    EString getDescription() const override;

protected:
    std::vector<Entry> m_entries; ///< 按实际插入顺序记录的多条条目
};

#endif // E_CMD_COPY_WITH_SUB_NODES_H
