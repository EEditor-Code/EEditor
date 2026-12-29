#include "ECmdAddNode.h"

#include <ECommonDefines.h>
#include <Node/EModel.h>

namespace
{

/**递归解除节点及其后代的 model 绑定(撤销后节点脱离模型)。*/
void clearModelRecursive(ENode* node)
{
    if (node == nullptr)
    {
        return;
    }
    node->setModel(nullptr);
    for (size_t i = 0; i < node->getChildCount(); ++i)
    {
        clearModelRecursive(node->getChild(static_cast<int>(i)).get());
    }
}

/**递归设置节点及其后代的 model 指针(重做时直接绑定, 不走 EModel::OnAddChild,
 *  避免再次生成 Add 命令)。*/
void setModelRecursive(ENode* node, EModel* model)
{
    if (node == nullptr)
    {
        return;
    }
    node->setModel(model);
    for (size_t i = 0; i < node->getChildCount(); ++i)
    {
        setModelRecursive(node->getChild(static_cast<int>(i)).get(), model);
    }
}

} // namespace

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
    clearModelRecursive(m_node.get());
}

void ECmdAddNode::redo()
{
    if (m_parent == nullptr || m_node == nullptr)
    {
        ELOG_ERROR("ECmdAddNode::redo: null parent or node");
        return;
    }

    // m_index < 0 表示追加到末尾; 否则按记录下标插入。
    int insertIndex = m_index;
    if (insertIndex < 0)
    {
        insertIndex = static_cast<int>(m_parent->getChildCount());
    }
    if (!m_parent->insertChild(insertIndex, m_node))
    {
        ELOG_ERROR("ECmdAddNode::redo: insert node '%s' into parent '%s' failed",
                   m_node->getName().c_str(), m_parent->getName().c_str());
        return;
    }
    // 直接绑定 model(不调用 EModel::OnAddChild, 避免重复生成 Add 命令)。
    setModelRecursive(m_node.get(), m_parent->getModel());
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
