// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "ENodeMetaProperty.h"

#include <atomic>
#include <cstdint>

namespace
{
/**矩阵属性变更序号(见 ENodeMetaProperty::getMatrixChangeSeq)*/
std::atomic<uint64_t> g_matrixChangeSeq{0};
}

uint64_t ENodeMetaProperty::getMatrixChangeSeq()
{
    return g_matrixChangeSeq.load(std::memory_order_relaxed);
}

void ENodeMetaProperty::setPropertyValue(const EVariant& newValue)
{
    // 仅设置属性值(写 meta 缓存并调用 setter), 不触发通知。
    // 无 setter 时只更新 meta 缓存, 由调用方自行同步 owner。
    value = newValue;
    if (m_funSetProperty != nullptr)
    {
        m_funSetProperty(m_owner, value);
    }
}

void ENodeMetaProperty::setPropertyValueAndNotify(const EVariant& newValue)
{
    // 写值前记录真实旧值(统一经 getPropertyValue: getter 优先同步缓存, 无 getter 回落缓存)
    EVariant oldValue;
    getPropertyValue(oldValue);

    setPropertyValue(newValue);

    // 矩阵属性变更计数: 供"父链变换可能已变"的判据(见 getMatrixChangeSeq 注释)
    if (name == "ui_matrix")
    {
        g_matrixChangeSeq.fetch_add(1, std::memory_order_relaxed);
    }
}

void ENodeMetaProperty::getPropertyValue(EVariant& result)
{
    if (m_funGetProperty != nullptr)
    {
        m_funGetProperty(m_owner, value);
    }

    result = value;
}

long ENodeMetaProperty::getTag()
{
    return static_cast<long>(reinterpret_cast<intptr_t>(this));
}
