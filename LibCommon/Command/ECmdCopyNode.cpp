#include "ECmdCopyNode.h"

#include <ECommonDefines.h>
#include <Node/EModel.h>

ECmdCopyNode::ECmdCopyNode() = default;

ECmdCopyNode::ECmdCopyNode(const ENodePtr& parent, const ENodePtr& node,
                           int index)
{
    if (parent == nullptr || node == nullptr)
    {
        return;
    }
    Entry entry;
    entry.parent = parent;
    entry.node = node;
    if (index < 0)
    {
        const int existingIndex = parent->getChildIndex(node);
        entry.index = existingIndex >= 0
            ? existingIndex : static_cast<int>(parent->getChildCount());
    }
    else
    {
        entry.index = index;
    }
    m_entries.push_back(std::move(entry));
}

ECmdCopyNode::ECmdCopyNode(std::vector<Entry> entries)
    : m_entries(std::move(entries))
{
}

ECmdCopyNode::~ECmdCopyNode() = default;

void ECmdCopyNode::undo()
{
    // 按条目逆序移除副本(后插入的先移除), 保证同父多副本的恢复顺序一致。
    for (auto it = m_entries.rbegin(); it != m_entries.rend(); ++it)
    {
        const Entry& entry = *it;
        if (entry.parent == nullptr || entry.node == nullptr)
        {
            ELOG_ERROR("ECmdCopyNode::undo: null parent or node");
            continue;
        }
        if (entry.parent->getChildIndex(entry.node) < 0)
        {
            ELOG_ERROR("ECmdCopyNode::undo: copy node '%s' is not a child of '%s'",
                       entry.node->getName().c_str(),
                       entry.parent->getName().c_str());
            continue;
        }
        if (!entry.parent->removeChild(entry.node))
        {
            ELOG_ERROR("ECmdCopyNode::undo: remove copy node '%s' from '%s' failed",
                       entry.node->getName().c_str(),
                       entry.parent->getName().c_str());
            continue;
        }
        if (entry.node->getParentCount() == 0)
        {
            entry.node->setModelRecursive(nullptr); // 彻底脱离模型: 递归解除 model 绑定
        }
    }
}

void ECmdCopyNode::redo()
{
    for (const Entry& entry : m_entries)
    {
        if (entry.parent == nullptr || entry.node == nullptr)
        {
            ELOG_ERROR("ECmdCopyNode::redo: null parent or node");
            continue;
        }
        if (entry.index < 0)
        {
            ELOG_ERROR("ECmdCopyNode::redo: invalid index %d for node '%s'",
                       entry.index, entry.node->getName().c_str());
            continue;
        }
        if (entry.parent->getChildIndex(entry.node) >= 0)
        {
            ELOG_ERROR("ECmdCopyNode::redo: copy node '%s' is already a child of '%s'",
                       entry.node->getName().c_str(),
                       entry.parent->getName().c_str());
            continue;
        }
        // insertChild 内部通过 setModelRecursive 完成副本及后代的 model 绑定。
        if (!entry.parent->insertChild(entry.index, entry.node))
        {
            ELOG_ERROR("ECmdCopyNode::redo: insert copy node '%s' into '%s' failed",
                       entry.node->getName().c_str(),
                       entry.parent->getName().c_str());
        }
    }
}

EString ECmdCopyNode::getDescription() const
{
    if (m_entries.empty())
    {
        return "Copy Node";
    }
    if (m_entries.size() == 1)
    {
        const ENodePtr& node = m_entries.front().node;
        if (node != nullptr)
        {
            const EString nodeName = node->getName();
            if (!nodeName.empty())
            {
                return "Copy Node " + nodeName;
            }
        }
        return "Copy Node";
    }
    return "Copy " + std::to_string(m_entries.size()) + " Nodes";
}
