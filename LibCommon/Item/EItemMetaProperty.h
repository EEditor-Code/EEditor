// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef EITEM_META_PROPERTY_H
#define EITEM_META_PROPERTY_H

#include <DefineLibCommon.h>
#include <SmartPtr/ESmartPtr.h>
#include <Variant/EString.h>
#include <Variant/EVariant.h>

#include <cstdint>
#include <map>

struct EItemMetaProperty;
/**EItemMetaProperty 的引用计数智能指针。*/
typedef ESmartPtr<EItemMetaProperty> EItemMetaPropertyPtr;
/**属性元信息: 描述一个属性的名称/类型/当前值/默认值/范围/显示属性等。
 * 由 EItemMeta 统一持有; 属性面板/序列化/撤销/RPC 共用这份元信息。*/
struct COMMON_DLL EItemMetaProperty : public Referenced
{
    /**属性名(代码名, 作为 EItemMeta 的查询键)。*/
    EString name;
    /**中文显示名(头文件 \nameCN; 空则回退属性名)。*/
    EString nameCN;
    /**类型名(如 "int"/"double"/"EString", 由注册流程写入)。*/
    EString typeName = "empty";
    /**当前值缓存(读写经 getter/setter 与 EItem 成员保持同步)。*/
    EVariant value;
    /**是否只读(属性面板不提供编辑)。*/
    bool ifReadOnly = false;
    /**是否在属性面板中显示。*/
    bool ifShowUI = true;
    /**UI 是否每帧读取该属性以同步显示值。*/
    bool ifSyncUIEveryFrame = false;
    /**为 true 时使用 enumNames 作为枚举候选。*/
    bool ifEnum = false;
    /**E...Ptr 成员标记(反射生成器写入): 值为指向另一 EItem 的引用,
     * 属性面板提供 Item 引用选择器; 普通 intptr_t(如 UI 树节点指针)
     * 保持 false, 面板按内嵌控件显示。*/
    bool ifItemRef = false;
    /**ifItemRef 时的可引用类型名(声明类型去掉 "Ptr", 如 EMyItemPtr→"EMyItem");
     * 非引用属性为空串。*/
    EString refClassName;
    /**所属属性组(通常为声明该成员的类名), 属性面板按组显示/隐藏。*/
    EString groupName;
    /**默认值 / 最小值 / 最大值(由反射或手动注册写入); 不适用时为空 EVariant。*/
    EVariant defaultValue;
    EVariant minValue;
    EVariant maxValue;
    /**单位(如 "mm"/"deg"); 无单位为空串。*/
    EString unitName;
    /**枚举值 → 显示名(ifEnum 为 true 时使用)。*/
    std::map<int, EString> enumNames;
    EString description;   ///< 中文说明(头文件 \brief 段)
    EString descriptionEN; ///< 英文说明(头文件 \~english 段; 空则显示回退中文)
    int index = 0;         ///< 头文件声明顺序(反射生成时写入); 0 表示未赋值(手动注册)
    int regOrder = 0;      ///< meta 内注册顺序, EItemMeta::addProperty 时全局递增; 父类成员先注册

    /**属性 setter/getter 函数指针: m_owner 为属性所属 EItem 的地址。*/
    typedef void (*Fun_setProperty)(intptr_t m_owner, const EVariant&);
    typedef void (*Fun_getProperty)(intptr_t m_owner, EVariant&);

    /**仅设置属性值(写缓存并调用 setter), 不触发通知。*/
    void setPropertyValue(const EVariant& value);
    /**设置属性值并更新矩阵变更序号(通知由上层负责)。*/
    void setPropertyValueAndNotify(const EVariant& value);
    /**读取属性值: 有 getter 时先经 getter 同步缓存, 再返回缓存值。*/
    void getPropertyValue(EVariant& value);

    /**ui_matrix 变更序号(全局单调递增): 每次矩阵属性经 setPropertyValueAndNotify 写值就 +1。
     * 供需要判断"父链变换可能已变"的读取方免去每帧重算。*/
    static uint64_t getMatrixChangeSeq();

    /**属性 setter/getter(由反射生成代码绑定)。*/
    Fun_setProperty m_funSetProperty = nullptr;
    Fun_getProperty m_funGetProperty = nullptr;

    /**属性所属对象的地址(作为参数传给 setter/getter)。*/
    intptr_t m_owner = 0;

    /**供外部程序使用的整型 tag: 本对象指针转 long。*/
    long getTag();
};


#endif // EITEM_META_PROPERTY_H
