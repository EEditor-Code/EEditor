#include "EItemVisitor.h"

#include <cstddef>

EItemVisitor::EItemVisitor()
{
}

EItemVisitor::~EItemVisitor()
{
}
    
void EItemVisitor::travelEItem( EItemPtr item, int depth)
{
    if(item == nullptr)
    {
        ELOG_ERROR("item is nullptr");
        return;
    }

    EItemPtr parentItem = nullptr;
    if (!m_stackItem.empty())
    {
        parentItem = m_stackItem.back();
    }

    if (handleEItem(item, depth, parentItem))
    {
        for (size_t i = 0; i < item->getChildCount(); ++i)
        {
            EItemPtr itemChild = item->getChild(static_cast<int>(i));
            m_stackItem.push_back(item);
            travelEItem(itemChild, depth + 1);
            m_stackItem.pop_back();
        }
    }
}

bool EItemVisitor::handleEItem(EItemPtr item, int depth, EItemPtr parentItem)
{
    EString strPre;
    for(int i = 0 ; i < depth; i++)
    {
        strPre.append("-");
    }

    if(parentItem != nullptr)
    {
        ELOG_DEBUG("%sName=%s,Depth=%d,ParentName=%s",strPre.data(), item->getName().data(), depth, parentItem->getName().data());
    }
    else 
    {
        ELOG_DEBUG("%sName=%s,Depth=%d",strPre.data(), item->getName().data(), depth);
    }

    return true;
}

void EItemVisitor::setName(const EString& name)
{
    m_name = name;
}

EString EItemVisitor::getName()
{
    return m_name;
}
