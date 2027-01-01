#include "ECmdMoveNode.h"

#include <ECommonDefines.h>
#include <Node/EModel.h>

ECmdMoveNode::ECmdMoveNode() = default;

ECmdMoveNode::ECmdMoveNode(const ENodePtr& node, const ENodePtr& newParent,
                           int newIndex)
{
    if (node == nullptr || newParent == nullptr || node->getParentCount() == 0)
    {
        return;
    }
    ENode* oldParentRaw = node->getParent(0);
    if (oldParentRaw == nullptr)
    {
        return;
    }
    Entry entry;
    entry.node = node;
    entry.oldParent = ENodePtr(oldParentRaw);
    entry.oldIndex = entry.oldParent->getChildIndex(node);
    entry.newParent = newParent;
    entry.newIndex = newIndex >= 0
        ? newIndex : static_cast<int>(newParent->getChildCount());
    if (entry.oldIndex < 0 || entry.newIndex < 0)
    {
        return;
    }
    m_entries.push_back(std::move(entry));
}

ECmdMoveNode::ECmdMoveNode(std::vector<Entry> entries)
    : m_entries(std::move(entries))
{
}

ECmdMoveNode::~ECmdMoveNode() = default;

void ECmdMoveNode::redo()
{
    for (const Entry& entry : m_entries)
    {
        if (entry.node == nullptr || entry.oldParent == nullptr
            || entry.newParent == nullptr)
        {
            ELOG_ERROR("ECmdMoveNode::redo: null node or parent");
            continue;
        }
        if (entry.newIndex < 0)
        {
            ELOG_ERROR("ECmdMoveNode::redo: invalid newIndex %d for node '%s'",
                       entry.newIndex, entry.node->getName().c_str());
            continue;
        }
        if (entry.oldParent->getChildIndex(entry.node) < 0)
        {
            ELOG_ERROR("ECmdMoveNode::redo: node '%s' is not a child of old parent '%s'",
                       entry.node->getName().c_str(),
                       entry.oldParent->getName().c_str());
            continue;
        }
        if (!entry.oldParent->removeChild(entry.node))
        {
            ELOG_ERROR("ECmdMoveNode::redo: remove node '%s' from old parent '%s' failed",
                       entry.node->getName().c_str(),
                       entry.oldParent->getName().c_str());
            continue;
        }
        if (!entry.newParent->insertChild(entry.newIndex, entry.node))
        {
            ELOG_ERROR("ECmdMoveNode::redo: insert node '%s' into new parent '%s' failed",
                       entry.node->getName().c_str(),
                       entry.newParent->getName().c_str());
            // 尝试回滚到原位置, 保持树与命令状态一致
            if (entry.oldIndex >= 0)
            {
                entry.oldParent->insertChild(entry.oldIndex, entry.node);
            }
        }
    }
}

void ECmdMoveNode::undo()
{
    // 按条目逆序恢复(后移的先恢复), 保证多选同父/父子同时选中时的顺序正确。
    for (auto it = m_entries.rbegin(); it != m_entries.rend(); ++it)
    {
        const Entry& entry = *it;
        if (entry.node == nullptr || entry.oldParent == nullptr
            || entry.newParent == nullptr)
        {
            ELOG_ERROR("ECmdMoveNode::undo: null node or parent");
            continue;
        }
        if (entry.oldIndex < 0)
        {
            ELOG_ERROR("ECmdMoveNode::undo: invalid oldIndex %d for node '%s'",
                       entry.oldIndex, entry.node->getName().c_str());
            continue;
        }
        if (entry.newParent->getChildIndex(entry.node) < 0)
        {
            ELOG_ERROR("ECmdMoveNode::undo: node '%s' is not a child of new parent '%s'",
                       entry.node->getName().c_str(),
                       entry.newParent->getName().c_str());
            continue;
        }
        if (!entry.newParent->removeChild(entry.node))
        {
            ELOG_ERROR("ECmdMoveNode::undo: remove node '%s' from new parent '%s' failed",
                       entry.node->getName().c_str(),
                       entry.newParent->getName().c_str());
            continue;
        }
        // insertChild 内部通过 setModelRecursive 自动恢复 model 绑定。
        if (!entry.oldParent->insertChild(entry.oldIndex, entry.node))
        {
            ELOG_ERROR("ECmdMoveNode::undo: insert node '%s' into old parent '%s' failed",
                       entry.node->getName().c_str(),
                       entry.oldParent->getName().c_str());
            // 尝试回滚到新父节点原下标, 保持树与命令状态一致
            if (entry.newIndex >= 0)
            {
                entry.newParent->insertChild(entry.newIndex, entry.node);
            }
        }
    }
}

EString ECmdMoveNode::getDescription() const
{
    if (m_entries.empty())
    {
        return "Move Node";
    }
    if (m_entries.size() == 1)
    {
        const ENodePtr& node = m_entries.front().node;
        if (node != nullptr)
        {
            const EString nodeName = node->getName();
            if (!nodeName.empty())
            {
                return "Move Node " + nodeName;
            }
        }
        return "Move Node";
    }
    return "Move " + std::to_string(m_entries.size()) + " Nodes";
}
