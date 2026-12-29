#include "EModel.h"
#include <Command/ECmdAddNode.h>
#include <Command/ECmdManager.h>
#include <Node/ENodeVisitorFinder.h>
#include <algorithm>

EModel::EModel()
{
    m_root = new ENode();
    m_root->setName("Tree Root");
    m_root->setModel(this);
}

void EModel::clearModelRecursive(ENode* node)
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

EModel::~EModel()
{
    if (m_root)
    {
        clearModelRecursive(m_root.get());
    }
}

ENodePtr EModel::getRoot()
{
    return m_root;
}

void EModel::setRoot(const ENodePtr& root)
{
    if (root == nullptr || root == m_root)
    {
        return;
    }
    if (m_root != nullptr)
    {
        clearModelRecursive(m_root.get());
    }
    m_selectedNodes.clear();
    m_root = root;
    bindModelRecursive(m_root.get());
}

ENodePtr EModel::getNodeById(int id)
{
    if (!m_root || id < 0)
    {
        return nullptr;
    }

    ENodeVisitorFinder visitor;
    visitor.targetId = id;
    visitor.travelENode(m_root);
    return visitor.targetNode;
}

void EModel::bindModelRecursive(ENode* node)
{
    if (node == nullptr)
    {
        return;
    }
    node->setModel(this);
    for (size_t i = 0; i < node->getChildCount(); ++i)
    {
        bindModelRecursive(node->getChild(static_cast<int>(i)).get());
    }
}

void EModel::OnAddChild(ENode* parent, ENode* node)
{
    if (node == nullptr)
    {
        return;
    }

    bindModelRecursive(node);

    // 命令记录抑制期间(初始化/批量构建等): 只绑定 model, 不生成命令。
    ECmdManager* cmdManager = ECmdManager::instance();
    if (cmdManager == nullptr || cmdManager->isSuppressed())
    {
        return;
    }

    // 记录新增节点命令(供 undo 追踪): 仅在给定父节点存在且属于当前模型时记录;
    // 根节点/游离节点(parent 为空或不属于本模型)不记录。
    if (parent == nullptr || parent->getModel() != this)
    {
        return;
    }

    const ENodePtr parentPtr(parent);
    const ENodePtr nodePtr(node);
    const int index = parent->getChildIndex(nodePtr);
    if (index < 0)
    {
        return;
    }
    ECmdAddNodePtr cmd(new ECmdAddNode(parentPtr, nodePtr, index));
    cmdManager->pushECmd(cmd);
}

void EModel::OnSelectionChanged(const std::vector<ENodePtr>& selectedNodes)
{
    m_selectedNodes = selectedNodes;
}

void EModel::OnDeleteSelection()
{
    if (m_selectedNodes.empty())
    {
        return;
    }

    // 浅删: 只移除选中节点本身，直接子节点按原顺序提升到父节点原位置。
    // 按操作前树深度升序处理，父子同时选中时先处理祖先，保证子节点先被提升。
    std::vector<ENodePtr> items;
    items.reserve(m_selectedNodes.size());
    for (const ENodePtr& item : m_selectedNodes)
    {
        if (item != nullptr && item->getParentCount() > 0)
        {
            items.push_back(item);
        }
    }
    auto depthOf = [](ENode* item) -> int
    {
        int depth = 0;
        ENode* cur = item != nullptr && item->getParentCount() > 0
            ? item->getParent(0) : nullptr;
        while (cur != nullptr && depth < 1000)
        {
            cur = cur->getParentCount() > 0 ? cur->getParent(0) : nullptr;
            ++depth;
        }
        return depth;
    };
    std::stable_sort(items.begin(), items.end(),
                     [&depthOf](const ENodePtr& a, const ENodePtr& b)
                     {
                         return depthOf(a.get()) < depthOf(b.get());
                     });

    std::vector<ENode*> removed;
    for (const ENodePtr& itemRef : items)
    {
        ENode* item = itemRef.get();
        if (item == nullptr || item->getParentCount() == 0)
        {
            continue;
        }
        ENode* parent = item->getParent(0);
        if (parent == nullptr)
        {
            continue;
        }
        int row = parent->getChildIndex(itemRef);
        if (row < 0)
        {
            continue;
        }

        // 先把直接子节点按原顺序提升到父节点原索引位置。
        std::vector<ENodePtr> children;
        children.reserve(item->getChildCount());
        for (size_t i = 0; i < item->getChildCount(); ++i)
        {
            children.push_back(item->getChild(i));
        }
        for (size_t k = 0; k < children.size(); ++k)
        {
            if (item->removeChild(children[k]))
            {
                parent->insertChild(row + static_cast<int>(k), children[k]);
            }
        }

        if (parent->removeChild(itemRef))
        {
            removed.push_back(item);
        }
    }

    if (removed.empty())
    {
        return;
    }

    // 只清理被删节点自身的选择状态(子节点已提升存活，保留其选择状态)。
    m_selectedNodes.erase(
        std::remove_if(m_selectedNodes.begin(), m_selectedNodes.end(),
                       [&removed](const ENodePtr& item)
                       {
                           if (item == nullptr)
                           {
                               return true;
                           }
                           for (ENode* r : removed)
                           {
                               if (r == item.get())
                               {
                                   return true;
                               }
                           }
                           return false;
                       }),
        m_selectedNodes.end());
}

void EModel::OnDeleteSelectionWithSubNodes()
{
    if (m_selectedNodes.empty())
    {
        return;
    }

    // 取快照: 后续移除会修改 m_selectedNodes，同时持有强引用保证节点存活。
    const std::vector<ENodePtr> selected = m_selectedNodes;

    // 查找所有选中节点的公共父节点: 全部选中节点父节点相同则统一从该父移除，
    // 父节点不同时退回逐个使用节点自身父节点移除。
    ENode* commonParent = nullptr;
    bool firstParent = true;
    bool hasCommonParent = true;
    for (const ENodePtr& item : selected)
    {
        if (item == nullptr)
        {
            continue;
        }
        ENode* parent = item->getParentCount() > 0
            ? item->getParent(0) : nullptr;
        if (firstParent)
        {
            commonParent = parent;
            firstParent = false;
        }
        else if (parent != commonParent)
        {
            hasCommonParent = false;
        }
    }

    std::vector<ENode*> removed;
    if (hasCommonParent && commonParent != nullptr)
    {
        for (const ENodePtr& item : selected)
        {
            if (item != nullptr && commonParent->removeChild(item))
            {
                removed.push_back(item.get());
            }
        }
    }
    else
    {
        for (const ENodePtr& item : selected)
        {
            if (item == nullptr)
            {
                continue;
            }
            ENode* parent = item->getParentCount() > 0
                ? item->getParent(0) : nullptr;
            if (parent != nullptr && parent->removeChild(item))
            {
                removed.push_back(item.get());
            }
        }
    }

    if (removed.empty())
    {
        return;
    }

    // 清理选择集: 被删节点及其后代退出选择。
    auto isRemovedOrDescendant = [&removed](ENode* item) -> bool
    {
        ENode* cur = item;
        int guard = 0;
        while (cur != nullptr && guard++ < 1000)
        {
            for (ENode* r : removed)
            {
                if (r == cur)
                {
                    return true;
                }
            }
            cur = cur->getParentCount() > 0 ? cur->getParent(0) : nullptr;
        }
        return false;
    };
    m_selectedNodes.erase(
        std::remove_if(m_selectedNodes.begin(), m_selectedNodes.end(),
                       [&isRemovedOrDescendant](const ENodePtr& item)
                       {
                           return item == nullptr
                               || isRemovedOrDescendant(item.get());
                       }),
        m_selectedNodes.end());
}

void EModel::OnChangeParentOfSelectin(const ENodePtr& newParent)
{
    if (newParent == nullptr || m_selectedNodes.empty())
    {
        return;
    }

    // 过滤可迁移的选中节点: 跳过空指针、新父节点自身、根/游离节点、
    // 会形成父子环的目标(新父节点是自己的后代)以及已在目标父节点下的节点。
    ENode* newParentRaw = newParent.get();
    std::vector<ENodePtr> movedNodes;
    movedNodes.reserve(m_selectedNodes.size());
    for (const ENodePtr& item : m_selectedNodes)
    {
        if (item == nullptr || item.get() == newParentRaw)
        {
            continue;
        }
        if (item->getParentCount() == 0)
        {
            continue;
        }
        if (newParent->isChildOf(item))
        {
            continue;
        }
        if (item->getParent(0) == newParentRaw)
        {
            continue;
        }
        movedNodes.push_back(item);
    }
    if (movedNodes.empty())
    {
        return;
    }

    // 仿照 OnDeleteSelectionWithSubNodes: 查找选中节点的公共父节点，
    // 公共父节点不存在(父节点不同)时退回逐个使用节点自身父节点。
    ENode* commonParent = nullptr;
    bool firstParent = true;
    bool hasCommonParent = true;
    for (const ENodePtr& item : movedNodes)
    {
        ENode* parent = item->getParentCount() > 0
            ? item->getParent(0) : nullptr;
        if (firstParent)
        {
            commonParent = parent;
            firstParent = false;
        }
        else if (parent != commonParent)
        {
            hasCommonParent = false;
        }
    }

    // 先从旧父节点移除，再依次挂到新的父节点下(先全部移除避免父子里同时选中时互相干扰)。
    if (hasCommonParent && commonParent != nullptr)
    {
        for (const ENodePtr& item : movedNodes)
        {
            commonParent->removeChild(item);
        }
    }
    else
    {
        for (const ENodePtr& item : movedNodes)
        {
            ENode* parent = item->getParentCount() > 0
                ? item->getParent(0) : nullptr;
            if (parent != nullptr)
            {
                parent->removeChild(item);
            }
        }
    }
    for (const ENodePtr& item : movedNodes)
    {
        newParent->addChild(item);
    }
}

const std::vector<ENodePtr>& EModel::getSelectedNodes() const
{
    return m_selectedNodes;
}

ENodePtr EModel::getLastSelection() const
{
    if (m_selectedNodes.empty())
    {
        return nullptr;
    }
    return m_selectedNodes.back();
}
