#include "EModel.h"
#include <Item/EItemVisitor.h>

namespace
{

class VisitorFindItemById : public EItemVisitor
{
public:
    int targetId = -1;
    EItemPtr foundItem;

    bool handleEItem(EItemPtr item, int depth, EItemPtr parentItem) override
    {
        (void)depth;
        (void)parentItem;

        if (item->getId() == targetId)
        {
            foundItem = item;
            return false;
        }
        return true;
    }
};

class VisitorCountItemType : public EItemVisitor
{
public:
    EString targetClassName;
    int count = 0;

    bool handleEItem(EItemPtr item, int depth, EItemPtr parentItem) override
    {
        (void)depth;
        (void)parentItem;

        if (item->getOrCreatMeta()->getClassName() == targetClassName)
        {
            ++count;
        }
        return true;
    }
};

void clearModelRecursive(EItem* item)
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

} // namespace

EModel::EModel()
{
    m_root = new EItem();
    m_root->setName("Tree Root");
    m_root->setModel(this);
}

EModel::~EModel()
{
    if (m_root)
    {
        clearModelRecursive(m_root.get());
    }
}

EItemPtr EModel::getItemTreeRoot()
{
    return m_root;
}

EItemPtr EModel::getItemById(int id)
{
    if (!m_root || id < 0)
    {
        return nullptr;
    }

    VisitorFindItemById visitor;
    visitor.targetId = id;
    visitor.travelEItem(m_root);
    return visitor.foundItem;
}

int EModel::checkItemTypeCount(const EString& className)
{
    if (!m_root)
    {
        return 0;
    }

    VisitorCountItemType visitor;
    visitor.targetClassName = className;
    visitor.travelEItem(m_root);
    return visitor.count;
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
