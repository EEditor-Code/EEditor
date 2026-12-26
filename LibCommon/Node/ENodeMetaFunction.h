// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef E_NODE_META_FUNCTION_H
#define E_NODE_META_FUNCTION_H

#include <DefineLibCommon.h>
#include <Node/ENodeMetaProperty.h>
#include <SmartPtr/ESmartPtr.h>
#include <Variant/EString.h>
#include <Variant/EVariant.h>

#include <cstddef>
#include <cstdint>
#include <vector>

struct ENodeMetaFunctionData;
class ENodeMetaFunction;
/**ENodeMetaFunction 的引用计数智能指针。*/
typedef ESmartPtr<ENodeMetaFunction> ENodeMetaFunctionPtr;
/**函数元信息: 描述一个可调用函数的名称/参数/返回属性及调用入口。
 * 由反射生成代码注册填充; 实际调用由派生类实现 callInternal。*/
class COMMON_DLL ENodeMetaFunction : public Referenced
{
public:
    /**函数类型。*/
    enum FunType
    {
        FREE,          ///< 自由函数
        CONSTRUCTOR,   ///< 构造函数
        CLASS_MEMBER   ///< 类成员函数(owner 为对象地址)
    };

    /**构造一个空函数元信息。*/
    ENodeMetaFunction();
    /**虚析构: 允许经基类指针销毁。*/
    virtual ~ENodeMetaFunction();

    /**禁止拷贝构造。*/
    ENodeMetaFunction(const ENodeMetaFunction&) = delete;
    /**禁止拷贝赋值。*/
    ENodeMetaFunction& operator=(const ENodeMetaFunction&) = delete;

    /**注册一个参数属性(按声明顺序追加)。*/
    void addProperty(const ENodeMetaPropertyPtr& p);
    /**按索引获取参数属性; 越界返回空指针。*/
    ENodeMetaPropertyPtr getProperty(int index);
    /**获取参数数量。*/
    size_t getPropertyCount();

    /**设置调用目标对象地址(CLASS_MEMBER 时使用)。*/
    void setOwner(intptr_t owner);
    /**获取调用目标对象地址。*/
    intptr_t getOwner();

    /**设置函数类型。*/
    void setFunType(FunType type);
    /**获取函数类型。*/
    FunType getFunType();

    /**设置函数名(注册键)。*/
    void setName(const EString& name);
    /**获取函数名。*/
    EString getName();

    /**设置所属函数组(通常为声明类名)。*/
    void setGroupName(const EString& name);
    /**获取所属函数组。*/
    EString getGroupName();

    /**设置头文件声明顺序。*/
    void setIndex(int index);
    /**获取头文件声明顺序。*/
    int getIndex();

    /**设置 meta 内注册顺序。*/
    void setRegOrder(int order);
    /**获取 meta 内注册顺序。*/
    int getRegOrder();

    /**设置返回值属性(无返回值时为空)。*/
    void setReturnProperty(const ENodeMetaPropertyPtr& p);
    /**获取返回值属性; 未设置时为空指针。*/
    ENodeMetaPropertyPtr getReturnProperty();

    /**调用函数: result 接收返回值(可为空), vList 为参数列表。*/
    void call(EVariant* result, std::vector<EVariant*> vList);
    /**调用函数(无参数)。*/
    void call(EVariant* result);
    /**调用函数(1 个参数)。*/
    void call(EVariant* result, EVariant* v1);
    /**调用函数(2 个参数)。*/
    void call(EVariant* result, EVariant* v1, EVariant* v2);
    /**调用函数(3 个参数)。*/
    void call(EVariant* result, EVariant* v1, EVariant* v2, EVariant* v3);
    /**调用函数(4 个参数)。*/
    void call(EVariant* result, EVariant* v1, EVariant* v2, EVariant* v3, EVariant* v4);
    /**调用函数(5 个参数)。*/
    void call(EVariant* result, EVariant* v1, EVariant* v2, EVariant* v3, EVariant* v4,
              EVariant* v5);

    /**函数类型(FREE / CONSTRUCTOR / CLASS_MEMBER)。*/
    FunType m_funType = FREE;
    /**函数名(注册键)。*/
    EString m_name;
    /**中文显示名(头文件 \nameCN; 空则回退显示代码名)。*/
    EString nameCN;
    /**所属函数组(通常为声明类名)。*/
    EString m_groupName;
    /**中文说明(头文件 \brief 段); 空串表示无说明。*/
    EString description;
    /**英文说明(\~english 段; 空则回退中文)。*/
    EString descriptionEN;
    /**头文件声明顺序(反射生成时写入); 0 表示未赋值(手动注册)。*/
    int m_index = 0;
    /**meta 内注册顺序, ENodeMeta::addFunction 时全局递增; 父类成员先注册。*/
    int m_regOrder = 0;

    /**供外部程序使用的整型 tag: 本对象指针转 long。*/
    long getTag();

protected:
    /**派生类实现: 执行实际调用; owner 为对象地址(自由函数可为 0)。*/
    virtual void callInternal(intptr_t owner, ...);

    /**实现细节(pimpl)。*/
    ENodeMetaFunctionData* m_data;

};

#endif // E_NODE_META_FUNCTION_H
