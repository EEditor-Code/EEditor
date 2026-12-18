#include "EModel.h"
#include <Item/EItemVisitorFinder.h>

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
