// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "EItemMeta.h"

#include <map>
#include <set>
#include <string>
#include <vector>

/** EVariant::EVariantType → 类型名(下标必须与 EVariant.h 的枚举顺序**逐一对应**)。
 *  ⚠️ 此表曾停留在旧枚举(缺 VEC2/VARIANT/列表/FILE_INFO), 从 VEC2 起全部错位且越界;
 *  新 JSON 序列化按 typeName 回退注册未知属性, 故在此校正并加静态断言锁死长度。*/
static const char* EItemMeta_typeStrArray[] = {
    "int",          // INT
    "double",       // DOUBLE
    "bool",         // BOOL
    "long",         // LONG
    "EVec2",        // VEC2
    "EVec3",        // VEC3
    "EVec4",        // VEC4
    "EColor",       // COLOR
    "EMatrix4x4",   // MATRIX_4X4
    "EString",      // STRING
    "EIntList",     // INT_LIST
    "EDoubleList",  // DOUBLE_LIST
    "EStringList",  // STRING_LIST
    "EBoolList",    // BOOL_LIST
    "intptr_t",     // ITEM_PTR
    "EItemRef",     // ITEM_REF
    "empty",        // EMPTY
    "EVariant"      // VARIANT
};
static_assert(sizeof(EItemMeta_typeStrArray) / sizeof(EItemMeta_typeStrArray[0])
                  == EVariant::VARIANT + 1,
              "EItemMeta_typeStrArray must match EVariant::EVariantType");

struct EItemMetaData
{
    std::vector<EItemMetaPropertyPtr> m_propertys;
    std::map<EString, size_t> m_mapPropFastIndex;
    std::vector<EItemMetaFunctionPtr> m_functions;
    std::map<EString, size_t> m_mapFunFastIndex;
    ///< 成员注册序号计数器:addFunction/addProperty 时全局递增,
    ///< 父类成员(基类构造时)先注册,故注册序天然反映"父类在前"
    int m_regOrderCounter = 0;

    /**属性面板中整组隐藏的组名(= 声明类名); 同样放 pimpl 保 ABI。*/
    std::set<EString> hiddenPropertyGroups;
};

EItemMeta::EItemMeta()
{
    m_data = new EItemMetaData;
}

EItemMeta::~EItemMeta()
{
    delete m_data;
}

EString EItemMeta::getClassName()
{
    return m_className;
}

void EItemMeta::setClassName(const EString& className)
{
    m_className = className;
}

EString EItemMeta::getClassDescription()
{
    return m_classDescription;
}

void EItemMeta::setClassDescription(const EString& classDescription)
{
    m_classDescription = classDescription;
}

void EItemMeta::addProperty(const EItemMetaPropertyPtr& p)
{
    if (!p)
    {
        return;
    }

    p->regOrder = ++m_data->m_regOrderCounter;
    m_data->m_propertys.push_back(p);
    m_data->m_mapPropFastIndex[p->name] = m_data->m_propertys.size() - 1;
}

void EItemMeta::addProperty(const EString& name, const EVariant& value)
{
    EItemMetaPropertyPtr newItem = new EItemMetaProperty();
    newItem->typeName = EItemMeta_typeStrArray[value.m_type];
    newItem->name = name;
    newItem->value = value;

    addProperty(newItem);
}

EItemMetaPropertyPtr EItemMeta::getProperty(int index)
{
    if (index < 0 || static_cast<size_t>(index) >= m_data->m_propertys.size())
    {
        return nullptr;
    }
    return m_data->m_propertys[static_cast<size_t>(index)];
}

EItemMetaPropertyPtr EItemMeta::getProperty(const EString& name)
{
    const auto it = m_data->m_mapPropFastIndex.find(name);
    if (it == m_data->m_mapPropFastIndex.end())
    {
        return nullptr;
    }
    return m_data->m_propertys[it->second];
}

size_t EItemMeta::getPropertyCount()
{
    return m_data->m_propertys.size();
}

void EItemMeta::addFunction(const EItemMetaFunctionPtr& fun)
{
    if (!fun)
    {
        return;
    }

    fun->setRegOrder(++m_data->m_regOrderCounter);
    m_data->m_functions.push_back(fun);
    m_data->m_mapFunFastIndex[fun->m_name] = m_data->m_functions.size() - 1;
}

EItemMetaFunctionPtr EItemMeta::getFunction(int index)
{
    if (index < 0 || static_cast<size_t>(index) >= m_data->m_functions.size())
    {
        return nullptr;
    }
    return m_data->m_functions[static_cast<size_t>(index)];
}

EItemMetaFunctionPtr EItemMeta::getFunction(const EString& name)
{
    const auto it = m_data->m_mapFunFastIndex.find(name);
    if (it == m_data->m_mapFunFastIndex.end())
    {
        return nullptr;
    }
    return m_data->m_functions[it->second];
}

size_t EItemMeta::getFunctionCount()
{
    return m_data->m_functions.size();
}

EString EItemMeta::getStrForDebug()
{
    EString str = "EItemMeta information:\n";

    str += EString("className=") + m_className + "\n";
    str += EString("property count=") + std::to_string(m_data->m_propertys.size()) + "\n";

    for (size_t i = 0; i < m_data->m_propertys.size(); ++i)
    {
        str += std::to_string(i) + " ";
        str += m_data->m_propertys[i]->name + " ";
        str += m_data->m_propertys[i]->value.getStrForDebug() + " ";
        str += m_data->m_propertys[i]->groupName;
        str += "\n";
    }

    str += EString("function count=") + std::to_string(m_data->m_functions.size()) + "\n";

    for (size_t i = 0; i < m_data->m_functions.size(); ++i)
    {
        str += std::to_string(i) + " ";
        str += m_data->m_functions[i]->m_name + " ";
        str += m_data->m_functions[i]->getReturnProperty()->typeName + " ";
        str += "(";
        for (size_t j = 0; j < m_data->m_functions[i]->getPropertyCount(); ++j)
        {
            str += m_data->m_functions[i]->getProperty(static_cast<int>(j))->typeName + ",";
        }
        str += ")\n";
    }

    return str;
}

void EItemMeta::setParentClassNames(const std::vector<std::string>& names)
{
    m_parentClassNames = names;
}

std::vector<std::string> EItemMeta::getParentClassNames() const
{
    return m_parentClassNames;
}

void EItemMeta::setPropertyGroupVisible(const EString& groupName, bool visible)
{
    if (visible)
    {
        m_data->hiddenPropertyGroups.erase(groupName);
    }
    else
    {
        m_data->hiddenPropertyGroups.insert(groupName);
    }
}

bool EItemMeta::isPropertyGroupVisible(const EString& groupName) const
{
    return m_data->hiddenPropertyGroups.find(groupName) == m_data->hiddenPropertyGroups.end();
}
