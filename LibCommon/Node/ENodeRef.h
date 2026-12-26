// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef E_NODE_REF_H
#define E_NODE_REF_H

#include <DefineLibCommon.h>
#include <Variant/EString.h>

class ENode;

/**对某个 ENode 的引用: 目标 id + 目标具体类型名 + (解析后的)目标指针。
 *  非拥有(弱指针), 序列化只落 id 与类型名; 反序列化时先按 id 构造未解析态,
 *  待目标节点创建后用 resolve() 按 id 回填指针。*/
class COMMON_DLL ENodeRef
{
public:
    /**构造空引用(id=0, 类型名为空, 指针为空)。*/
    ENodeRef();
    /**按 id + 类型名构造未解析引用(反序列化的中间态; id<=0 视为空引用)。*/
    explicit ENodeRef(int id, const EString& typeName = EString());
    /**由对象构造: 取对象的 id 与具体类型名并缓存指针; item 为空等价于空引用。*/
    explicit ENodeRef(ENode* item);

    /**获取记录的 id(空引用为 0)。*/
    int getId() const;
    /**获取目标对象的具体类型名(类名, 如 "ENodeDemo"); 未记录时为空串。*/
    const EString& getTypeName() const;
    /**设置目标对象的具体类型名。*/
    void setTypeName(const EString& typeName);
    /**获取目标对象指针; 未解析或为空引用时返回 nullptr。*/
    ENode* getNode() const;
    /**是否已解析到目标对象。*/
    bool isResolved() const;

    /**按 id 回填目标指针: 仅当已记录 id>0 且 item->getId() 与之一致时成功。*/
    bool resolve(ENode* item);

    /**重置为空引用。*/
    void reset();

private:
    int m_id = 0;            ///< 目标对象 id(0 表示空引用)
    EString m_typeName;      ///< 目标对象的具体类型名(类名)
    ENode* m_node = nullptr; ///< 目标对象指针(非拥有; 未解析时为 nullptr)
};

#endif // E_NODE_REF_H
