// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "EItemRef.h"
#include "EItem.h"

EItemRef::EItemRef()
{
}

EItemRef::EItemRef(int id, const EString& typeName)
{
    if (id > 0)
    {
        m_id = id;
        m_typeName = typeName;
    }
}

EItemRef::EItemRef(EItem* item)
{
    if (item != nullptr)
    {
        m_id = item->getId();
        m_typeName = item->getOrCreatMeta()->getClassName();
        m_item = item;
    }
}

int EItemRef::getId() const
{
    return m_id;
}

const EString& EItemRef::getTypeName() const
{
    return m_typeName;
}

void EItemRef::setTypeName(const EString& typeName)
{
    m_typeName = typeName;
}

EItem* EItemRef::getItem() const
{
    return m_item;
}

bool EItemRef::isResolved() const
{
    return m_item != nullptr;
}

bool EItemRef::resolve(EItem* item)
{
    if (item == nullptr || m_id <= 0 || item->getId() != m_id)
    {
        return false;
    }
    m_item = item;
    return true;
}

void EItemRef::reset()
{
    m_id = 0;
    m_typeName.clear();
    m_item = nullptr;
}
