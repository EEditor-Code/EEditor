// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "ENodeMetaFunction.h"

#include <cstdint>

struct ENodeMetaFunctionData
{
    ENodeMetaPropertyPtr m_valueReturn;            ///< 返回值属性(默认 void)
    std::vector<ENodeMetaPropertyPtr> m_propertys; ///< 参数属性(按声明顺序)
    intptr_t m_owner = 0;                          ///< 调用目标对象地址
};

ENodeMetaFunction::ENodeMetaFunction()
{
    m_data = new ENodeMetaFunctionData;
    m_data->m_valueReturn = new ENodeMetaProperty();
    m_data->m_valueReturn->typeName = "void";
}

ENodeMetaFunction::~ENodeMetaFunction()
{
    delete m_data;
}

void ENodeMetaFunction::addProperty(const ENodeMetaPropertyPtr& p)
{
    m_data->m_propertys.push_back(p);
}

ENodeMetaPropertyPtr ENodeMetaFunction::getProperty(int index)
{
    if (index >= 0 && static_cast<size_t>(index) < m_data->m_propertys.size())
    {
        return m_data->m_propertys[static_cast<size_t>(index)];
    }
    return nullptr;
}

size_t ENodeMetaFunction::getPropertyCount()
{
    return m_data->m_propertys.size();
}

void ENodeMetaFunction::setOwner(intptr_t owner)
{
    m_data->m_owner = owner;
}

intptr_t ENodeMetaFunction::getOwner()
{
    return m_data->m_owner;
}

void ENodeMetaFunction::setFunType(FunType type)
{
    m_funType = type;
}

ENodeMetaFunction::FunType ENodeMetaFunction::getFunType()
{
    return m_funType;
}

void ENodeMetaFunction::setName(const EString& name)
{
    m_name = name;
}

EString ENodeMetaFunction::getName()
{
    return m_name;
}

void ENodeMetaFunction::setGroupName(const EString& name)
{
    m_groupName = name;
}

EString ENodeMetaFunction::getGroupName()
{
    return m_groupName;
}

void ENodeMetaFunction::setIndex(int index)
{
    m_index = index;
}

int ENodeMetaFunction::getIndex()
{
    return m_index;
}

void ENodeMetaFunction::setRegOrder(int order)
{
    m_regOrder = order;
}

int ENodeMetaFunction::getRegOrder()
{
    return m_regOrder;
}

void ENodeMetaFunction::setReturnProperty(const ENodeMetaPropertyPtr& p)
{
    m_data->m_valueReturn = p;
}

ENodeMetaPropertyPtr ENodeMetaFunction::getReturnProperty()
{
    return m_data->m_valueReturn;
}

void ENodeMetaFunction::call(EVariant* result, std::vector<EVariant*> vList)
{
    if (vList.size() == 0)
    {
        call(result);
    }
    else if (vList.size() == 1)
    {
        call(result, vList[0]);
    }
    else if (vList.size() == 2)
    {
        call(result, vList[0], vList[1]);
    }
    else if (vList.size() == 3)
    {
        call(result, vList[0], vList[1], vList[2]);
    }
    else if (vList.size() == 4)
    {
        call(result, vList[0], vList[1], vList[2], vList[3]);
    }
    else if (vList.size() == 5)
    {
        call(result, vList[0], vList[1], vList[2], vList[3], vList[4]);
    }
}

void ENodeMetaFunction::call(EVariant* result)
{
    callInternal(static_cast<intptr_t>(0), result);
}

void ENodeMetaFunction::call(EVariant* result, EVariant* v1)
{
    callInternal(static_cast<intptr_t>(0), result, v1);
}

void ENodeMetaFunction::call(EVariant* result, EVariant* v1, EVariant* v2)
{
    callInternal(static_cast<intptr_t>(0), result, v1, v2);
}

void ENodeMetaFunction::call(EVariant* result, EVariant* v1, EVariant* v2, EVariant* v3)
{
    callInternal(static_cast<intptr_t>(0), result, v1, v2, v3);
}

void ENodeMetaFunction::call(EVariant* result, EVariant* v1, EVariant* v2, EVariant* v3, EVariant* v4)
{
    callInternal(static_cast<intptr_t>(0), result, v1, v2, v3, v4);
}

void ENodeMetaFunction::call(EVariant* result, EVariant* v1, EVariant* v2, EVariant* v3, EVariant* v4,
                             EVariant* v5)
{
    callInternal(static_cast<intptr_t>(0), result, v1, v2, v3, v4, v5);
}

long ENodeMetaFunction::getTag()
{
    return static_cast<long>(reinterpret_cast<intptr_t>(this));
}

void ENodeMetaFunction::callInternal(intptr_t /*owner*/, ...)
{
}
