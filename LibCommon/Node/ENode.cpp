// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "ENode.h"
#include "ECommonDefines.h"
#include "EID.h"
#include "ENodeMeta.h"
#include "EModel.h"
#include "ENode_autogen.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <unordered_set>
#include <vector>

ENode::ENode()
{
    m_id = EID::generateId();
    ENode_construct_autogen(this);
}

void ENode::clearModelRecursive(ENode* item)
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

ENode::~ENode()
{
    // 断开子项回指本项的裸指针，避免父项先析构后子项持有悬空父指针。
    // 注意：这里不能调 removeChild（会触发 unref 重入释放），
    // 只做列表清理，子项强引用由 m_nodeListChild 析构时统一释放。
    for (const ENodePtr& child : m_nodeListChild)
    {
        if (!child)
        {
            continue;
        }
        std::vector<ENode*>& parents = child->m_nodeListParent;
        parents.erase(std::remove(parents.begin(), parents.end(), this), parents.end());
    }
}

void ENode::setName(const char* strName)
{
    m_name = strName;
}

void ENode::setName(const EString& strName)
{
    this->m_name = strName;
}

EString ENode::getName()
{
    return m_name;
}

EString ENode::getType()
{
    return m_type;
}

void ENode::setDescription(const char* strName)
{
    this->m_description = strName;
}

EString ENode::getDescription()
{
    return this->m_description;
}

void ENode::setModel(EModel* model)
{
    m_model = model;
}

EModel* ENode::getModel() const
{
    return m_model;
}

bool ENode::addChild(const ENodePtr& childNodeRef)
{
    ENode* childNode = childNodeRef.get();
    if (childNode == nullptr)
    {
        return false;
    }
    // 防环: 本项不能是 childNode 的后代(否则挂接后形成父子环)。
    if (childNode == this || isChildOf(childNodeRef))
    {
        ELOG_ERROR("ENode: cannot add an ancestor (or self) as a child");
        return false;
    }

    // 重复挂载检查: 直接扫描子项列表, 不再走额外函数。
    for (const ENodePtr& child : m_nodeListChild)
    {
        if (child.get() == childNode)
        {
            ELOG_ERROR("Node \"%s\" is already a child of Node \"%s\", ignoring call",
                    childNode->getName().data(), this->getName().data());
            return false;
        }
    }

    m_nodeListChild.push_back(childNode);
    try
    {
        childNode->m_nodeListParent.push_back(this);
    }
    catch (...)
    {
        // 第二次 push 失败：回滚父项侧的强引用，保持双向关系一致
        m_nodeListChild.pop_back();
        throw;
    }

    if (m_model)
    {
        m_model->OnAddChild(this, childNode);
    }
    else
    {
        clearModelRecursive(childNode);
    }

    return true;
}

bool ENode::insertChild(int index, const ENodePtr& childNodeRef)
{
    ENode* child = childNodeRef.get();
    if (child == nullptr)
    {
        return false;
    }
    if (child == this || isChildOf(childNodeRef))
    {
        ELOG_ERROR("ENode: cannot insert an ancestor (or self) as a child");
        return false;
    }
    // 重复挂载检查: 直接扫描子项列表
    for (const ENodePtr& existing : m_nodeListChild)
    {
        if (existing.get() == child)
        {
            ELOG_ERROR("Node \"%s\" is already a child of Node \"%s\", ignoring call",
                    child->getName().data(), this->getName().data());
            return false;
        }
    }

    ENodeList& _children = m_nodeListChild;
    const int size = static_cast<int>(_children.size());
    int insertIndex = index;
    if (insertIndex < 0)
    {
        insertIndex = 0;
    }
    else if (insertIndex > size)
    {
        insertIndex = size;
    }

    _children.insert(_children.begin() + insertIndex, child);
    try
    {
        child->m_nodeListParent.push_back(this);
    }
    catch (...)
    {
        // 第二次插入失败：回滚子项列表，保持双向关系一致
        _children.erase(_children.begin() + insertIndex);
        throw;
    }
    return true;
}

bool ENode::removeChild(int index, int numChildrenToRemove)
{
    const int childCount = static_cast<int>(m_nodeListChild.size());
    if (index < 0 || numChildrenToRemove <= 0 || index >= childCount)
    {
        return false;
    }
    // 先与剩余数量比较，避免 index + numChildrenToRemove 的有符号溢出
    const int remaining = childCount - index;
    const int count = (numChildrenToRemove > remaining) ? remaining : numChildrenToRemove;
    const int endOfRemoveRange = index + count;

    // 解除子项回指本项的父指针(同类可直接访问私有成员)
    for(int i = index; i < endOfRemoveRange; i++)
    {
        ENode* child = m_nodeListChild[i].get();
        if (child == nullptr)
        {
            continue;
        }
        std::vector<ENode*>& parents = child->m_nodeListParent;
        parents.erase(std::remove(parents.begin(), parents.end(), this), parents.end());
    }

    m_nodeListChild.erase(m_nodeListChild.begin()+index, m_nodeListChild.begin()+endOfRemoveRange);
    return true;
}

bool ENode::removeChild(const ENodePtr& childNode)
{
    const int index = getChildIndex(childNode);
    return index >= 0 && removeChild(index, 1);
}

bool ENode::removeChildrenAll()
{
    if (m_nodeListChild.empty())
    {
        return false;
    }
    // 先解除各子项回指本项的父指针，再清空列表
    // (clear 释放强引用，子项无其他引用时随之析构)
    for (size_t i = 0; i < m_nodeListChild.size(); ++i)
    {
        ENode* child = m_nodeListChild[i].get();
        if (child == nullptr)
        {
            continue;
        }
        std::vector<ENode*>& parents = child->m_nodeListParent;
        parents.erase(std::remove(parents.begin(), parents.end(), this), parents.end());
    }
    m_nodeListChild.clear();
    return true;
}

ENodePtr ENode::getChild(int index)
{
    if (index >= 0 && index < static_cast<int>(m_nodeListChild.size()))
    {
        return m_nodeListChild[index];
    }
    return ENodePtr();
}

size_t ENode::getChildCount()
{
    return m_nodeListChild.size();
}

int ENode::getChildIndex(const ENodePtr& childNode)
{
    const ENode* target = childNode.get();
    for (size_t i = 0; i < m_nodeListChild.size(); ++i)
    {
        if (m_nodeListChild[i].get() == target)
        {
            return static_cast<int>(i);
        }
    }
    return -1; // node not found.
}

ENode* ENode::getParent(int index)
{
    if (index >= 0 && index < static_cast<int>(m_nodeListParent.size()))
    {
        return m_nodeListParent[index];
    }
    return nullptr;
}

size_t ENode::getParentCount()
{
    return m_nodeListParent.size();
}

int ENode::getParentIndex(const ENodePtr& parentNode)
{
    const ENode* target = parentNode.get();
    for (size_t i = 0; i < m_nodeListParent.size(); ++i)
    {
        if (m_nodeListParent[i] == target)
        {
            return static_cast<int>(i);
        }
    }
    return -1; // node not found.
}

bool ENode::isParentOf(const ENodePtr& childNode) const
{
    const ENode* node = childNode.get();
    if (node == nullptr)
    {
        return false;
    }
    std::vector<const ENode*> stack;
    std::unordered_set<const ENode*> visited;
    stack.push_back(node);
    while (!stack.empty())
    {
        const ENode* current = stack.back();
        stack.pop_back();
        if (!visited.insert(current).second)
        {
            continue;
        }
        for (ENode* parent : current->m_nodeListParent)
        {
            if (parent == this)
            {
                return true;
            }
            if (parent != nullptr)
            {
                stack.push_back(parent);
            }
        }
    }
    return false;
}

bool ENode::isChildOf(const ENodePtr& parentNode) const
{
    const ENode* target = parentNode.get();
    if (target == nullptr)
    {
        return false;
    }
    std::vector<const ENode*> stack;
    std::unordered_set<const ENode*> visited;
    stack.push_back(this);
    while (!stack.empty())
    {
        const ENode* current = stack.back();
        stack.pop_back();
        if (!visited.insert(current).second)
        {
            continue;
        }
        for (ENode* parent : current->m_nodeListParent)
        {
            if (parent == target)
            {
                return true;
            }
            if (parent != nullptr)
            {
                stack.push_back(parent);
            }
        }
    }
    return false;
}

void ENode::setAttached(intptr_t ptr)
{
    m_attached = ptr;
}

intptr_t ENode::getAttached()
{
    return m_attached;
}

ENodeMetaPtr ENode::getOrCreatMeta()
{
    if(m_nodeMeta == nullptr)
    {
        if(m_fun_createMeta != nullptr)
        {
            m_nodeMeta = m_fun_createMeta(this);
        }
        else
        {
            m_nodeMeta = new ENodeMeta();
            m_nodeMeta->setClassName(m_type);
        }
    }

    return m_nodeMeta;
}

ENodeMetaPtr ENode::getMeta() const
{
    return m_nodeMeta;
}

void ENode::setMeta(ENodeMetaPtr meta)
{
    m_nodeMeta = meta;
}

void ENode::setFunCreateMeta(Fun_createMeta fun)
{
    m_fun_createMeta = fun;
}

void ENode::setId(int id)
{
    m_id = id;
    EID::ensureNextIdAbove(id);
}

EString ENode::getStrForDebug()
{
    EString str = "ENode information:\n";

    str += EString("name=")+this->m_name+"\n";
    str += EString("type=")+this->m_type+"\n";
    str += EString("child count=")+std::to_string(this->m_nodeListChild.size())+"\n";
    str += EString("parent count=")+std::to_string(this->m_nodeListParent.size())+"\n";

    return str;
}
