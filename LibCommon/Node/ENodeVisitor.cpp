#include "ENodeVisitor.h"

#include <cstddef>

ENodeVisitor::ENodeVisitor()
{
}

ENodeVisitor::~ENodeVisitor()
{
}
    
void ENodeVisitor::travelENode( ENodePtr item, int depth)
{
    if(item == nullptr)
    {
        ELOG_ERROR("item is nullptr");
        return;
    }

    ENodePtr parentNode = nullptr;
    if (!m_stackNode.empty())
    {
        parentNode = m_stackNode.back();
    }

    if (handleENode(item, depth, parentNode))
    {
        for (size_t i = 0; i < item->getChildCount(); ++i)
        {
            ENodePtr itemChild = item->getChild(static_cast<int>(i));
            m_stackNode.push_back(item);
            travelENode(itemChild, depth + 1);
            m_stackNode.pop_back();
        }
    }
}

bool ENodeVisitor::handleENode(ENodePtr item, int depth, ENodePtr parentNode)
{
    EString strPre;
    for(int i = 0 ; i < depth; i++)
    {
        strPre.append("-");
    }

    if(parentNode != nullptr)
    {
        ELOG_DEBUG("%sName=%s,Depth=%d,ParentName=%s",strPre.data(), item->getName().data(), depth, parentNode->getName().data());
    }
    else 
    {
        ELOG_DEBUG("%sName=%s,Depth=%d",strPre.data(), item->getName().data(), depth);
    }

    return true;
}

void ENodeVisitor::setName(const EString& name)
{
    m_name = name;
}

EString ENodeVisitor::getName()
{
    return m_name;
}
