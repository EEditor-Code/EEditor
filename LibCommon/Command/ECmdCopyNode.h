// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef E_CMD_COPY_NODE_H
#define E_CMD_COPY_NODE_H

#include <Command/ECmd.h>
#include <Node/ENode.h>

#include <vector>

class ECmdCopyNode;
/**ECmdCopyNode 的引用计数智能指针。*/
typedef ESmartPtr<ECmdCopyNode> ECmdCopyNodePtr;

/**复制节点命令: 记录已创建并插入父节点的副本及其插入下标;
 * undo 移除副本, redo 按原下标插回副本。支持多选批量(一次 undo/redo 处理全部副本)。*/
class COMMON_DLL ECmdCopyNode : public ECmd
{
public:
    /**单条复制条目: 记录副本所属父节点、副本节点与插入下标。*/
    struct Entry
    {
        ENodePtr parent;  ///< 副本插入的父节点
        ENodePtr node;    ///< 复制出的副本节点(强引用保活, 供 redo 插回)
        int index = -1;   ///< 副本在 parent 中的下标
    };

    ECmdCopyNode();
    ECmdCopyNode(const ENodePtr& parent, const ENodePtr& node, int index = -1);
    explicit ECmdCopyNode(std::vector<Entry> entries);
    virtual ~ECmdCopyNode();

    /**撤销: 按条目逆序把副本从父节点移除, 无其他父时递归解除 model 绑定。*/
    void undo() override;
    /**重做: 按条目顺序把副本按原下标插回父节点(insertChild 自动绑定 model)。*/
    void redo() override;

    EString getDescription() const override;

protected:
    std::vector<Entry> m_entries; ///< 按实际插入顺序记录的多条条目
};

#endif // E_CMD_COPY_NODE_H
