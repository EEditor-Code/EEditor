// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "EItemMetaFunction.h"

#include <cstdint>

struct EItemMetaFunctionData
{
    EItemMetaPropertyPtr m_valueReturn;            ///< 返回值属性(默认 void)
    std::vector<EItemMetaPropertyPtr> m_propertys; ///< 参数属性(按声明顺序)
    intptr_t m_owner = 0;                          ///< 调用目标对象地址
};

EItemMetaFunction::EItemMetaFunction()
{
    m_data = new EItemMetaFunctionData;
    m_data->m_valueReturn = new EItemMetaProperty();
    m_data->m_valueReturn->typeName = "void";
}

EItemMetaFunction::~EItemMetaFunction()
{
    delete m_data;
}

void EItemMetaFunction::addProperty(const EItemMetaPropertyPtr& p)
{
    m_data->m_propertys.push_back(p);
}

EItemMetaPropertyPtr EItemMetaFunction::getProperty(int index)
{
    if (index >= 0 && static_cast<size_t>(index) < m_data->m_propertys.size())
    {
        return m_data->m_propertys[static_cast<size_t>(index)];
    }
    return nullptr;
}

size_t EItemMetaFunction::getPropertyCount()
{
    return m_data->m_propertys.size();
}

void EItemMetaFunction::setOwner(intptr_t owner)
{
    m_data->m_owner = owner;
}

intptr_t EItemMetaFunction::getOwner()
{
    return m_data->m_owner;
}

void EItemMetaFunction::setFunType(FunType type)
{
    m_funType = type;
}

EItemMetaFunction::FunType EItemMetaFunction::getFunType()
{
    return m_funType;
}

void EItemMetaFunction::setName(const EString& name)
{
    m_name = name;
}

EString EItemMetaFunction::getName()
{
    return m_name;
}

void EItemMetaFunction::setGroupName(const EString& name)
{
    m_groupName = name;
}

EString EItemMetaFunction::getGroupName()
{
    return m_groupName;
}

void EItemMetaFunction::setIndex(int index)
{
    m_index = index;
}

int EItemMetaFunction::getIndex()
{
    return m_index;
}

void EItemMetaFunction::setRegOrder(int order)
{
    m_regOrder = order;
}

int EItemMetaFunction::getRegOrder()
{
    return m_regOrder;
}

void EItemMetaFunction::setReturnProperty(const EItemMetaPropertyPtr& p)
{
    m_data->m_valueReturn = p;
}

EItemMetaPropertyPtr EItemMetaFunction::getReturnProperty()
{
    return m_data->m_valueReturn;
}

void EItemMetaFunction::call(EVariant* result, std::vector<EVariant*> vList)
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

void EItemMetaFunction::call(EVariant* result)
{
    callInternal(static_cast<intptr_t>(0), result);
}

void EItemMetaFunction::call(EVariant* result, EVariant* v1)
{
    callInternal(static_cast<intptr_t>(0), result, v1);
}

void EItemMetaFunction::call(EVariant* result, EVariant* v1, EVariant* v2)
{
    callInternal(static_cast<intptr_t>(0), result, v1, v2);
}

void EItemMetaFunction::call(EVariant* result, EVariant* v1, EVariant* v2, EVariant* v3)
{
    callInternal(static_cast<intptr_t>(0), result, v1, v2, v3);
}

void EItemMetaFunction::call(EVariant* result, EVariant* v1, EVariant* v2, EVariant* v3, EVariant* v4)
{
    callInternal(static_cast<intptr_t>(0), result, v1, v2, v3, v4);
}

void EItemMetaFunction::call(EVariant* result, EVariant* v1, EVariant* v2, EVariant* v3, EVariant* v4,
                             EVariant* v5)
{
    callInternal(static_cast<intptr_t>(0), result, v1, v2, v3, v4, v5);
}

long EItemMetaFunction::getTag()
{
    return static_cast<long>(reinterpret_cast<intptr_t>(this));
}

void EItemMetaFunction::callInternal(intptr_t /*owner*/, ...)
{
}
