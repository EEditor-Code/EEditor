#include "ECmdCopyWithSubNodes.h"

#include <ECommonDefines.h>
#include <Node/EModel.h>

ECmdCopyWithSubNodes::ECmdCopyWithSubNodes() = default;

ECmdCopyWithSubNodes::ECmdCopyWithSubNodes(const ENodePtr& parent,
                                           const ENodePtr& node, int index)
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

ECmdCopyWithSubNodes::ECmdCopyWithSubNodes(std::vector<Entry> entries)
    : m_entries(std::move(entries))
{
}

ECmdCopyWithSubNodes::~ECmdCopyWithSubNodes() = default;

void ECmdCopyWithSubNodes::undo()
{
    // 按条目逆序移除副本子树(后插入的先移除), 保证同父多副本的顺序一致。
    for (auto it = m_entries.rbegin(); it != m_entries.rend(); ++it)
    {
        const Entry& entry = *it;
        if (entry.parent == nullptr || entry.node == nullptr)
        {
            ELOG_ERROR("ECmdCopyWithSubNodes::undo: null parent or node");
            continue;
        }
        if (entry.parent->getChildIndex(entry.node) < 0)
        {
            ELOG_ERROR("ECmdCopyWithSubNodes::undo: copy node '%s' is not a child of '%s'",
                       entry.node->getName().c_str(),
                       entry.parent->getName().c_str());
            continue;
        }
        if (!entry.parent->removeChild(entry.node))
        {
            ELOG_ERROR("ECmdCopyWithSubNodes::undo: remove copy node '%s' from '%s' failed",
                       entry.node->getName().c_str(),
                       entry.parent->getName().c_str());
            continue;
        }
        if (entry.node->getParentCount() == 0)
        {
            // 彻底脱离模型: 递归解除整棵副本子树的 model 绑定。
            entry.node->setModelRecursive(nullptr);
        }
    }
}

void ECmdCopyWithSubNodes::redo()
{
    for (const Entry& entry : m_entries)
    {
        if (entry.parent == nullptr || entry.node == nullptr)
        {
            ELOG_ERROR("ECmdCopyWithSubNodes::redo: null parent or node");
            continue;
        }
        if (entry.index < 0)
        {
            ELOG_ERROR("ECmdCopyWithSubNodes::redo: invalid index %d for node '%s'",
                       entry.index, entry.node->getName().c_str());
            continue;
        }
        if (entry.parent->getChildIndex(entry.node) >= 0)
        {
            ELOG_ERROR("ECmdCopyWithSubNodes::redo: copy node '%s' is already a child of '%s'",
                       entry.node->getName().c_str(),
                       entry.parent->getName().c_str());
            continue;
        }
        // insertChild 内部通过 setModelRecursive 完成副本及整棵子树的 model 绑定。
        if (!entry.parent->insertChild(entry.index, entry.node))
        {
            ELOG_ERROR("ECmdCopyWithSubNodes::redo: insert copy node '%s' into '%s' failed",
                       entry.node->getName().c_str(),
                       entry.parent->getName().c_str());
        }
    }
}

EString ECmdCopyWithSubNodes::getDescription() const
{
    if (m_entries.empty())
    {
        return "Copy Sub Tree";
    }
    if (m_entries.size() == 1)
    {
        const ENodePtr& node = m_entries.front().node;
        if (node != nullptr)
        {
            const EString nodeName = node->getName();
            if (!nodeName.empty())
            {
                return "Copy Sub Tree " + nodeName;
            }
        }
        return "Copy Sub Tree";
    }
    return "Copy " + std::to_string(m_entries.size()) + " Sub Trees";
}
