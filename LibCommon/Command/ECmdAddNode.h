// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef E_CMD_ADD_NODE_H
#define E_CMD_ADD_NODE_H

#include <Command/ECmd.h>
#include <Node/ENode.h>

class ECmdAddNode;
/**ECmdAddNode 的引用计数智能指针。*/
typedef ESmartPtr<ECmdAddNode> ECmdAddNodePtr;

/**新增节点命令: 记录父节点、待加入节点与插入位置, undo/redo 负责移除/加入节点。
 * index < 0 表示追加到父节点末尾(addChild); 否则插入到指定下标(insertChild)。
 * 命令持有父节点与新节点的强引用: 撤销后节点仍存活, redo 时插回同一对象。*/
class COMMON_DLL ECmdAddNode : public ECmd
{
public:
    ECmdAddNode(const ENodePtr& parent, const ENodePtr& node, int index = -1);
    virtual ~ECmdAddNode();

    /**撤销: 把节点从父节点移除, 并解除其 model 绑定。*/
    void undo() override;
    /**重做: 把节点按记录的 index 重新加入父节点。*/
    void redo() override;

    EString getDescription() const override;

protected:
    ENodePtr m_parent; ///< 目标父节点
    ENodePtr m_node;   ///< 被加入的节点
    int m_index = -1;  ///< 插入下标; <0 表示追加到末尾
};

#endif // E_CMD_ADD_NODE_H
