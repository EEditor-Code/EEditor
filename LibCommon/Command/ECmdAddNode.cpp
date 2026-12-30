#include "ECmdAddNode.h"

#include <ECommonDefines.h>
#include <Node/EModel.h>

ECmdAddNode::ECmdAddNode(const ENodePtr& parent, const ENodePtr& node, int index)
    : m_parent(parent)
    , m_node(node)
    , m_index(index)
{
}

ECmdAddNode::~ECmdAddNode() = default;

void ECmdAddNode::undo()
{
    if (m_parent == nullptr || m_node == nullptr)
    {
        ELOG_ERROR("ECmdAddNode::undo: null parent or node");
        return;
    }
    if (!m_parent->removeChild(m_node))
    {
        ELOG_ERROR("ECmdAddNode::undo: remove node '%s' from parent '%s' failed",
                   m_node->getName().c_str(), m_parent->getName().c_str());
        return;
    }
    if (m_node->getParentCount() == 0)
    {
        m_node->setModelRecursive(nullptr); // 彻底脱离树: 递归解除 model 绑定
    }
}

void ECmdAddNode::redo()
{
    if (m_parent == nullptr || m_node == nullptr)
    {
        ELOG_ERROR("ECmdAddNode::redo: null parent or node");
        return;
    }

    // m_index < 0 表示追加到末尾; 否则按记录下标插入。
    // insertChild 内部会通过 setModelRecursive 完成 model 绑定。
    int insertIndex = m_index;
    if (insertIndex < 0)
    {
        insertIndex = static_cast<int>(m_parent->getChildCount());
    }
    if (!m_parent->insertChild(insertIndex, m_node))
    {
        ELOG_ERROR("ECmdAddNode::redo: insert node '%s' into parent '%s' failed",
                   m_node->getName().c_str(), m_parent->getName().c_str());
    }
}

EString ECmdAddNode::getDescription() const
{
    if (m_node == nullptr)
    {
        return "Add Node";
    }
    const EString nodeName = m_node->getName();
    if (nodeName.empty())
    {
        return "Add Node";
    }
    return "Add Node " + nodeName;
}
