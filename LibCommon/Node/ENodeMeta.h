// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef E_NODE_META_H
#define E_NODE_META_H

#include <DefineLibCommon.h>
#include <Node/ENodeMetaFunction.h>
#include <Node/ENodeMetaProperty.h>
#include <SmartPtr/ESmartPtr.h>
#include <Variant/EString.h>

#include <cstddef>
#include <string>
#include <vector>

struct ENodeMetaData;
class ENodeMeta;
/**ENodeMeta 的引用计数智能指针。*/
typedef ESmartPtr<ENodeMeta> ENodeMetaPtr;
/**类元信息: 描述一个 ENode 派生类的类名、属性列表与函数列表。
 * 由反射生成代码注册填充; 属性面板/序列化/撤销/RPC 等共享同一份元信息。*/
class COMMON_DLL ENodeMeta : public Referenced
{
public:
    /**构造一个空元信息: 无类名、无属性、无函数。*/
    ENodeMeta();
    /**虚析构: 允许经基类指针销毁。*/
    virtual ~ENodeMeta();

    /**禁止拷贝构造(元信息由智能指针管理, 不支持值语义复制)。*/
    ENodeMeta(const ENodeMeta&) = delete;
    /**禁止拷贝赋值。*/
    ENodeMeta& operator=(const ENodeMeta&) = delete;

    /**获取类名。*/
    EString getClassName();
    /**设置类名(由注册流程写入, 通常等于声明类名)。*/
    void setClassName(const EString& className);

    /**获取类说明(供 UI/文档显示)。*/
    EString getClassDescription();
    /**设置类说明(供 UI/文档显示)。*/
    void setClassDescription(const EString& classDescription);

    /**注册一个属性(追加到属性列表并设置注册序号)。
     *  同名属性可重复注册; 按名称查询返回最后一次注册的实例。*/
    void addProperty(const ENodeMetaPropertyPtr& p);
    /**以名称 + 初始值创建并注册一个属性; typeName 由 EVariant 的类型推导。*/
    void addProperty(const EString& name, const EVariant& value);

    /**按索引获取属性; 越界返回空指针。*/
    ENodeMetaPropertyPtr getProperty(int index);
    /**按名称获取属性; 未找到返回空指针。*/
    ENodeMetaPropertyPtr getProperty(const EString& name);

    /**获取已注册属性数量。*/
    size_t getPropertyCount();

    /**注册一个函数(追加到函数列表并设置注册序号)。*/
    void addFunction(const ENodeMetaFunctionPtr& fun);
    /**按索引获取函数; 越界返回空指针。*/
    ENodeMetaFunctionPtr getFunction(int index);
    /**按名称获取函数; 未找到返回空指针。*/
    ENodeMetaFunctionPtr getFunction(const EString& name);
    /**获取已注册函数数量。*/
    size_t getFunctionCount();

    /**返回调试字符串: 类名、属性/函数数量及各成员的简要信息。*/
    EString getStrForDebug();

    // === 父类链(反射生成时在类型节点上写入完整祖先名列表) ===
    /**设置父类名列表(从直接基类到最顶层)。*/
    void setParentClassNames(const std::vector<std::string>& names);
    /**获取父类名列表。*/
    std::vector<std::string> getParentClassNames() const;

    // === 属性组可见性(属性面板按声明类整组隐藏) ===
    //
    // 组名 = 反射生成时写入的 prop->groupName / fun->getGroupName(), 通常即声明该成员的类名。
    // 仅影响属性面板显示, 不改变 meta 数据、序列化或 RPC 行为。
    /**隐藏/恢复某个属性组(按组名); visible=false 表示隐藏。*/
    void setPropertyGroupVisible(const EString& groupName, bool visible);
    /**返回属性组是否可见(从未隐藏时为 true)。*/
    bool isPropertyGroupVisible(const EString& groupName) const;

protected:
    EString m_className;                         ///< 类名
    EString m_classDescription;                  ///< 类说明
    ENodeMetaData* m_data;                       ///< 属性/函数列表等实现细节(pimpl, 保持 ABI 稳定)
    std::vector<std::string> m_parentClassNames; ///< 父类名列表
};

#endif // E_NODE_META_H
