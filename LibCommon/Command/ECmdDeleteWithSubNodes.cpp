#include "ECmdDeleteWithSubNodes.h"

#include <ECommonDefines.h>
#include <Node/EModel.h>

ECmdDeleteWithSubNodes::ECmdDeleteWithSubNodes() = default;

ECmdDeleteWithSubNodes::ECmdDeleteWithSubNodes(const ENodePtr& parent,
                                               const ENodePtr& node,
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
    m_entries.push_back(std::move(entry));
}

ECmdDeleteWithSubNodes::ECmdDeleteWithSubNodes(std::vector<Entry> entries)
    : m_entries(std::move(entries))
{
}

ECmdDeleteWithSubNodes::~ECmdDeleteWithSubNodes() = default;

void ECmdDeleteWithSubNodes::redo()
{
    for (const Entry& entry : m_entries)
    {
        if (entry.parent == nullptr || entry.node == nullptr)
        {
            ELOG_ERROR("ECmdDeleteWithSubNodes::redo: null parent or node");
            continue;
        }
        if (!entry.parent->removeChild(entry.node))
        {
            ELOG_ERROR("ECmdDeleteWithSubNodes::redo: remove node '%s' from parent '%s' failed",
                       entry.node->getName().c_str(),
                       entry.parent->getName().c_str());
            continue;
        }
        if (entry.node->getParentCount() == 0)
        {
            entry.node->setModelRecursive(nullptr); // 彻底脱离树: 递归解除 model 绑定
        }
    }
}

void ECmdDeleteWithSubNodes::undo()
{
    // 按条目逆序恢复(后删的先恢复), 保证同父多选与父子同时选中时的顺序正确。
    for (auto it = m_entries.rbegin(); it != m_entries.rend(); ++it)
    {
        const Entry& entry = *it;
        if (entry.parent == nullptr || entry.node == nullptr)
        {
            ELOG_ERROR("ECmdDeleteWithSubNodes::undo: null parent or node");
            continue;
        }
        if (entry.index < 0)
        {
            ELOG_ERROR("ECmdDeleteWithSubNodes::undo: invalid index %d for node '%s'",
                       entry.index, entry.node->getName().c_str());
            continue;
        }
        if (entry.parent->getChildIndex(entry.node) >= 0)
        {
            ELOG_ERROR("ECmdDeleteWithSubNodes::undo: node '%s' is already a child of '%s'",
                       entry.node->getName().c_str(),
                       entry.parent->getName().c_str());
            continue;
        }
        // insertChild 内部会通过 setModelRecursive 完成 node 及其后代的 model 绑定。
        if (!entry.parent->insertChild(entry.index, entry.node))
        {
            ELOG_ERROR("ECmdDeleteWithSubNodes::undo: insert node '%s' into parent '%s' failed",
                       entry.node->getName().c_str(),
                       entry.parent->getName().c_str());
        }
    }
}

EString ECmdDeleteWithSubNodes::getDescription() const
{
    if (m_entries.empty())
    {
        return "Delete With Sub Nodes";
    }
    if (m_entries.size() == 1)
    {
        const ENodePtr& node = m_entries.front().node;
        if (node != nullptr)
        {
            const EString nodeName = node->getName();
            if (!nodeName.empty())
            {
                return "Delete With Sub Nodes " + nodeName;
            }
        }
        return "Delete With Sub Nodes";
    }
    return "Delete " + std::to_string(m_entries.size())
        + " Nodes With Sub Nodes";
}
