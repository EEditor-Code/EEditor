// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "ENodeRef.h"
#include "ENode.h"

ENodeRef::ENodeRef()
{
}

ENodeRef::ENodeRef(int id, const EString& typeName)
{
    if (id > 0)
    {
        m_id = id;
        m_typeName = typeName;
    }
}

ENodeRef::ENodeRef(ENode* item)
{
    if (item != nullptr)
    {
        m_id = item->getId();
        m_typeName = item->getOrCreatMeta()->getClassName();
        m_node = item;
    }
}

int ENodeRef::getId() const
{
    return m_id;
}

const EString& ENodeRef::getTypeName() const
{
    return m_typeName;
}

void ENodeRef::setTypeName(const EString& typeName)
{
    m_typeName = typeName;
}

ENode* ENodeRef::getNode() const
{
    return m_node;
}

bool ENodeRef::isResolved() const
{
    return m_node != nullptr;
}

bool ENodeRef::resolve(ENode* item)
{
    if (item == nullptr || m_id <= 0 || item->getId() != m_id)
    {
        return false;
    }
    m_node = item;
    return true;
}

void ENodeRef::reset()
{
    m_id = 0;
    m_typeName.clear();
    m_node = nullptr;
}
