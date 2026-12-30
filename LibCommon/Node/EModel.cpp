#include "EModel.h"
#include <Command/ECmdAddNode.h>
#include <Command/ECmdDeleteNode.h>
#include <Command/ECmdDeleteWithSubNodes.h>
#include <Command/ECmdManager.h>
#include <Node/ENodeVisitorFinder.h>
#include <algorithm>

EModel::EModel()
{
    m_root = new ENode();
    m_root->setName("Tree Root");
    m_root->setModel(this);
}

EModel::~EModel()
{
    if (m_root)
    {
        m_root->setModelRecursive(nullptr);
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
        m_root->setModelRecursive(nullptr);
    }
    m_selectedNodes.clear();
    m_root = root;
    m_root->setModelRecursive(this);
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

void EModel::OnAddChild(const ENodePtr& parent, const ENodePtr& node, int index)
{
    if (parent == nullptr || node == nullptr)
    {
        return;
    }
    if (index < 0)
    {
        index = parent->getChildIndex(node);
        if (index < 0)
        {
            return;
        }
    }
    ECmdManager* cmdManager = ECmdManager::instance();
    if (cmdManager == nullptr || cmdManager->isSuppressed())
    {
        return;
    }
    ECmdAddNodePtr cmd(new ECmdAddNode(parent, node, index));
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

    ECmdManager* cmdManager = ECmdManager::instance();
    const bool recordCmd = cmdManager != nullptr && !cmdManager->isSuppressed();
    std::vector<ECmdDeleteNode::Entry> entries;
    if (recordCmd)
    {
        entries.reserve(items.size());
    }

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

        ECmdDeleteNode::Entry entry;
        if (recordCmd)
        {
            entry.parent = ENodePtr(parent);
            entry.node = itemRef;
            entry.index = row;
            entry.children = children;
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
            if (item->getParentCount() == 0)
            {
                item->setModelRecursive(nullptr); // 彻底脱离模型: 递归解除 model 绑定
            }
            removed.push_back(item);
            if (recordCmd)
            {
                entries.push_back(std::move(entry));
            }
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

    // 函数末尾: 本次浅删(多选也只)构造一个 ECmdDeleteNode 命令入栈。
    if (recordCmd && !entries.empty())
    {
        ECmdDeleteNodePtr cmd(new ECmdDeleteNode(std::move(entries)));
        cmdManager->pushECmd(cmd);
    }
}

void EModel::OnDeleteSelectionWithSubNodes()
{
    if (m_selectedNodes.empty())
    {
        return;
    }

    // 取快照: 后续移除会修改 m_selectedNodes，同时持有强引用保证节点存活。
    const std::vector<ENodePtr> selected = m_selectedNodes;

    ECmdManager* cmdManager = ECmdManager::instance();
    const bool recordCmd = cmdManager != nullptr && !cmdManager->isSuppressed();
    std::vector<ECmdDeleteWithSubNodes::Entry> entries;
    if (recordCmd)
    {
        entries.reserve(selected.size());
    }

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
            if (item == nullptr)
            {
                continue;
            }
            const int row = commonParent->getChildIndex(item);
            if (commonParent->removeChild(item))
            {
                removed.push_back(item.get());
                if (recordCmd && row >= 0)
                {
                    ECmdDeleteWithSubNodes::Entry entry;
                    entry.parent = ENodePtr(commonParent);
                    entry.node = item;
                    entry.index = row;
                    entries.push_back(std::move(entry));
                }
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
            if (parent == nullptr)
            {
                continue;
            }
            const int row = parent->getChildIndex(item);
            if (parent->removeChild(item))
            {
                removed.push_back(item.get());
                if (recordCmd && row >= 0)
                {
                    ECmdDeleteWithSubNodes::Entry entry;
                    entry.parent = ENodePtr(parent);
                    entry.node = item;
                    entry.index = row;
                    entries.push_back(std::move(entry));
                }
            }
        }
    }

    if (removed.empty())
    {
        return;
    }

    // 被删节点彻底脱离模型: 递归解除自身及子树的 model 绑定(多父仍挂别处时保留)。
    for (ENode* removedNode : removed)
    {
        if (removedNode != nullptr && removedNode->getParentCount() == 0)
        {
            removedNode->setModelRecursive(nullptr);
        }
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

    // 函数末尾: 本次深删(多选也只)构造一个 ECmdDeleteWithSubNodes 命令入栈。
    if (recordCmd && !entries.empty())
    {
        ECmdDeleteWithSubNodesPtr cmd(
            new ECmdDeleteWithSubNodes(std::move(entries)));
        cmdManager->pushECmd(cmd);
    }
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
