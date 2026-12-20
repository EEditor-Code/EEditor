#include "EModel.h"
#include <Item/EItemVisitorFinder.h>
#include <algorithm>

EModel::EModel()
{
    m_root = new EItem();
    m_root->setName("Tree Root");
    m_root->setModel(this);
}

void EModel::clearModelRecursive(EItem* item)
{
    if (item == nullptr)
    {
        return;
    }

    item->setModel(nullptr);

    for (size_t i = 0; i < item->getChildCount(); ++i)
    {
        clearModelRecursive(item->getChild(static_cast<int>(i)).get());
    }
}

EModel::~EModel()
{
    if (m_root)
    {
        clearModelRecursive(m_root.get());
    }
}

EItemPtr EModel::getRoot()
{
    return m_root;
}

EItemPtr EModel::getItemById(int id)
{
    if (!m_root || id < 0)
    {
        return nullptr;
    }

    EItemVisitorFinder visitor;
    visitor.targetId = id;
    visitor.travelEItem(m_root);
    return visitor.targetItem;
}

void EModel::OnAddChild(EItem* item)
{
    if (item == nullptr)
    {
        return;
    }

    item->setModel(this);

    for (size_t i = 0; i < item->getChildCount(); ++i)
    {
        OnAddChild(item->getChild(static_cast<int>(i)).get());
    }
}

void EModel::OnSelectionChanged(const std::vector<EItemPtr>& selectedItems)
{
    m_selectedItems = selectedItems;
}

void EModel::OnDeleteSelection()
{
    if (m_selectedItems.empty())
    {
        return;
    }

    // 浅删: 只移除选中节点本身，直接子节点按原顺序提升到父节点原位置。
    // 按操作前树深度升序处理，父子同时选中时先处理祖先，保证子节点先被提升。
    std::vector<EItemPtr> items;
    items.reserve(m_selectedItems.size());
    for (const EItemPtr& item : m_selectedItems)
    {
        if (item != nullptr && item->getParentCount() > 0)
        {
            items.push_back(item);
        }
    }
    auto depthOf = [](EItem* item) -> int
    {
        int depth = 0;
        EItem* cur = item != nullptr && item->getParentCount() > 0
            ? item->getParent(0) : nullptr;
        while (cur != nullptr && depth < 1000)
        {
            cur = cur->getParentCount() > 0 ? cur->getParent(0) : nullptr;
            ++depth;
        }
        return depth;
    };
    std::stable_sort(items.begin(), items.end(),
                     [&depthOf](const EItemPtr& a, const EItemPtr& b)
                     {
                         return depthOf(a.get()) < depthOf(b.get());
                     });

    std::vector<EItem*> removed;
    for (const EItemPtr& itemRef : items)
    {
        EItem* item = itemRef.get();
        if (item == nullptr || item->getParentCount() == 0)
        {
            continue;
        }
        EItem* parent = item->getParent(0);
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
        std::vector<EItemPtr> children;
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
    m_selectedItems.erase(
        std::remove_if(m_selectedItems.begin(), m_selectedItems.end(),
                       [&removed](const EItemPtr& item)
                       {
                           if (item == nullptr)
                           {
                               return true;
                           }
                           for (EItem* r : removed)
                           {
                               if (r == item.get())
                               {
                                   return true;
                               }
                           }
                           return false;
                       }),
        m_selectedItems.end());
}

void EModel::OnDeleteSelectionWithSubItem()
{
    if (m_selectedItems.empty())
    {
        return;
    }

    // 取快照: 后续移除会修改 m_selectedItems，同时持有强引用保证节点存活。
    const std::vector<EItemPtr> selected = m_selectedItems;

    // 查找所有选中节点的公共父节点: 全部选中节点父节点相同则统一从该父移除，
    // 父节点不同时退回逐个使用节点自身父节点移除。
    EItem* commonParent = nullptr;
    bool firstParent = true;
    bool hasCommonParent = true;
    for (const EItemPtr& item : selected)
    {
        if (item == nullptr)
        {
            continue;
        }
        EItem* parent = item->getParentCount() > 0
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

    std::vector<EItem*> removed;
    if (hasCommonParent && commonParent != nullptr)
    {
        for (const EItemPtr& item : selected)
        {
            if (item != nullptr && commonParent->removeChild(item))
            {
                removed.push_back(item.get());
            }
        }
    }
    else
    {
        for (const EItemPtr& item : selected)
        {
            if (item == nullptr)
            {
                continue;
            }
            EItem* parent = item->getParentCount() > 0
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
    auto isRemovedOrDescendant = [&removed](EItem* item) -> bool
    {
        EItem* cur = item;
        int guard = 0;
        while (cur != nullptr && guard++ < 1000)
        {
            for (EItem* r : removed)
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
    m_selectedItems.erase(
        std::remove_if(m_selectedItems.begin(), m_selectedItems.end(),
                       [&isRemovedOrDescendant](const EItemPtr& item)
                       {
                           return item == nullptr
                               || isRemovedOrDescendant(item.get());
                       }),
        m_selectedItems.end());
}

void EModel::OnChangeParentOfSelectin(const EItemPtr& newParent)
{
    if (newParent == nullptr || m_selectedItems.empty())
    {
        return;
    }

    // 过滤可迁移的选中节点: 跳过空指针、新父节点自身、根/游离节点、
    // 会形成父子环的目标(新父节点是自己的后代)以及已在目标父节点下的节点。
    EItem* newParentRaw = newParent.get();
    std::vector<EItemPtr> movedItems;
    movedItems.reserve(m_selectedItems.size());
    for (const EItemPtr& item : m_selectedItems)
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
        movedItems.push_back(item);
    }
    if (movedItems.empty())
    {
        return;
    }

    // 仿照 OnDeleteSelectionWithSubItem: 查找选中节点的公共父节点，
    // 公共父节点不存在(父节点不同)时退回逐个使用节点自身父节点。
    EItem* commonParent = nullptr;
    bool firstParent = true;
    bool hasCommonParent = true;
    for (const EItemPtr& item : movedItems)
    {
        EItem* parent = item->getParentCount() > 0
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
        for (const EItemPtr& item : movedItems)
        {
            commonParent->removeChild(item);
        }
    }
    else
    {
        for (const EItemPtr& item : movedItems)
        {
            EItem* parent = item->getParentCount() > 0
                ? item->getParent(0) : nullptr;
            if (parent != nullptr)
            {
                parent->removeChild(item);
            }
        }
    }
    for (const EItemPtr& item : movedItems)
    {
        newParent->addChild(item);
    }
}

const std::vector<EItemPtr>& EModel::getSelectedItems() const
{
    return m_selectedItems;
}

EItemPtr EModel::getLastSelection() const
{
    if (m_selectedItems.empty())
    {
        return nullptr;
    }
    return m_selectedItems.back();
}
