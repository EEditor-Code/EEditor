#include "ECmdDeleteNode.h"

#include <ECommonDefines.h>
#include <Node/EModel.h>

ECmdDeleteNode::ECmdDeleteNode() = default;

ECmdDeleteNode::ECmdDeleteNode(const ENodePtr& parent, const ENodePtr& node,
                               int index)
{
    if (parent == nullptr || node == nullptr)
    {
        return;
    }
    Entry entry;
    entry.parent = parent;
    entry.node = node;
    entry.index = index >= 0 ? index : parent->getChildIndex(node);
    const size_t childCount = node->getChildCount();
    entry.children.reserve(childCount);
    for (size_t i = 0; i < childCount; ++i)
    {
        entry.children.push_back(node->getChild(static_cast<int>(i)));
    }
    m_entries.push_back(std::move(entry));
}

ECmdDeleteNode::ECmdDeleteNode(std::vector<Entry> entries)
    : m_entries(std::move(entries))
{
}

ECmdDeleteNode::~ECmdDeleteNode() = default;

void ECmdDeleteNode::redo()
{
    for (const Entry& entry : m_entries)
    {
        if (entry.parent == nullptr || entry.node == nullptr)
        {
            ELOG_ERROR("ECmdDeleteNode::redo: null parent or node");
            continue;
        }
        const int row = entry.parent->getChildIndex(entry.node);
        if (row < 0)
        {
            ELOG_ERROR("ECmdDeleteNode::redo: node '%s' is not a child of '%s'",
                       entry.node->getName().c_str(),
                       entry.parent->getName().c_str());
            continue;
        }

        // 先把直接子节点按原顺序提升到父节点的 row 位置。
        for (size_t k = 0; k < entry.children.size(); ++k)
        {
            const ENodePtr& child = entry.children[k];
            if (child == nullptr)
            {
                continue;
            }
            if (!entry.node->removeChild(child))
            {
                ELOG_ERROR("ECmdDeleteNode::redo: remove child '%s' from node '%s' failed",
                           child->getName().c_str(),
                           entry.node->getName().c_str());
                continue;
            }
            if (!entry.parent->insertChild(row + static_cast<int>(k), child))
            {
                ELOG_ERROR("ECmdDeleteNode::redo: promote child '%s' to parent '%s' failed",
                           child->getName().c_str(),
                           entry.parent->getName().c_str());
            }
        }

        // 再移除节点本身。
        if (!entry.parent->removeChild(entry.node))
        {
            ELOG_ERROR("ECmdDeleteNode::redo: remove node '%s' from parent '%s' failed",
                       entry.node->getName().c_str(),
                       entry.parent->getName().c_str());
            continue;
        }
        if (entry.node->getParentCount() == 0)
        {
            entry.node->setModelRecursive(nullptr); // 节点已无子节点: 脱离树后清 model 绑定
        }
    }
}

void ECmdDeleteNode::undo()
{
    // 按条目逆序恢复(后删的先恢复), 保证父子同时选中时的嵌套关系正确。
    for (auto it = m_entries.rbegin(); it != m_entries.rend(); ++it)
    {
        const Entry& entry = *it;
        if (entry.parent == nullptr || entry.node == nullptr)
        {
            ELOG_ERROR("ECmdDeleteNode::undo: null parent or node");
            continue;
        }
        if (entry.index < 0)
        {
            ELOG_ERROR("ECmdDeleteNode::undo: invalid index %d for node '%s'",
                       entry.index, entry.node->getName().c_str());
            continue;
        }
        if (entry.parent->getChildIndex(entry.node) >= 0)
        {
            ELOG_ERROR("ECmdDeleteNode::undo: node '%s' is already a child of '%s'",
                       entry.node->getName().c_str(),
                       entry.parent->getName().c_str());
            continue;
        }

        // 先把节点按原下标插回父节点(insertChild 自动完成 model 绑定)。
        if (!entry.parent->insertChild(entry.index, entry.node))
        {
            ELOG_ERROR("ECmdDeleteNode::undo: insert node '%s' into parent '%s' failed",
                       entry.node->getName().c_str(),
                       entry.parent->getName().c_str());
            continue;
        }

        // 再把当时被提升的子节点按原顺序移回节点下。
        for (size_t k = 0; k < entry.children.size(); ++k)
        {
            const ENodePtr& child = entry.children[k];
            if (child == nullptr)
            {
                continue;
            }
            if (entry.parent->getChildIndex(child) < 0)
            {
                ELOG_ERROR("ECmdDeleteNode::undo: promoted child '%s' not under parent '%s'",
                           child->getName().c_str(),
                           entry.parent->getName().c_str());
                continue;
            }
            if (!entry.parent->removeChild(child))
            {
                ELOG_ERROR("ECmdDeleteNode::undo: remove promoted child '%s' from parent '%s' failed",
                           child->getName().c_str(),
                           entry.parent->getName().c_str());
                continue;
            }
            if (!entry.node->insertChild(static_cast<int>(k), child))
            {
                ELOG_ERROR("ECmdDeleteNode::undo: restore child '%s' under node '%s' failed",
                           child->getName().c_str(),
                           entry.node->getName().c_str());
            }
        }
    }
}

EString ECmdDeleteNode::getDescription() const
{
    if (m_entries.empty())
    {
        return "Delete Node";
    }
    if (m_entries.size() == 1)
    {
        const ENodePtr& node = m_entries.front().node;
        if (node != nullptr)
        {
            const EString nodeName = node->getName();
            if (!nodeName.empty())
            {
                return "Delete Node " + nodeName;
            }
        }
        return "Delete Node";
    }
    return "Delete " + std::to_string(m_entries.size()) + " Nodes";
}
