// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef E_VARIANT_H
#define E_VARIANT_H

#include <DefineLibCommon.h>
#include "EMatrix4x4.h"
#include "EVec2.h"
#include "EVec3.h"
#include "EVec4.h"
#include "EString.h"
#include <FileInfo/EFileInfo.h>
#include <Node/ENodeRef.h>
#include <SmartPtr/ESmartPtr.h>
#include <cstdint>
#include <type_traits>
#include <vector>

class ENode;
/**ENode 的智能指针(与 Node/ENode.h 的同名 typedef 等价;
 *  此处提前声明供本头文件使用, 避免包含 Node/ENode.h 造成循环依赖)。*/
typedef ESmartPtr<ENode> ENodePtr;

using EIntList    = std::vector<int>;
using EDoubleList = std::vector<double>;
using EStringList = std::vector<EString>;
using EBoolList   = std::vector<bool>;

class COMMON_DLL EVariant
{
public:
    enum EVariantType
    {
        INT,
        DOUBLE,
        BOOL,
        LONG,
        VEC2,
        VEC3,
        VEC4,
        COLOR,
        MATRIX_4X4,
        STRING,
        FILEINFO,
        INT_LIST,
        DOUBLE_LIST,
        STRING_LIST,
        BOOL_LIST,
        NODE_PTR,
        NODE_REF,
        EMPTY,
        VARIANT
    };
    enum AsVariantTag { AsVariant };

    EVariant();
    EVariant(int value);
    EVariant(long value);
    EVariant(double value);
    EVariant(bool value);
    EVariant(const EVec2& value);
    EVariant(const EVec3& value);
    EVariant(const EVec4& value);
    EVariant(const EColor& value);
    EVariant(const EMatrix4x4& value);
    EVariant(const EString& value);
    EVariant(const char* value);
    EVariant(const EIntList& value);
    EVariant(const EDoubleList& value);
    EVariant(const EStringList& value);
    EVariant(const EBoolList& value);
    /**文件信息(EFileInfo): 仿 ENodeRef, 堆上拷贝一份 EFileInfo(按路径重建)。*/
    EVariant(const EFileInfo& value);
    EVariant(const ENodeRef& value);
    /**智能指针节点引用(ENodePtr)支持: 映射为 NODE_PTR, value_ptr 存裸地址(不持有强引用)。*/
    EVariant(const ENodePtr& value);
    /**派生 ENodePtr(ESmartPtr<T>, T 派生自 ENode): 精确匹配, 避免经 operator bool 的歧义。*/
    template <typename T,
              typename std::enable_if<std::is_convertible<T*, ENode*>::value, int>::type = 0>
    EVariant(const ESmartPtr<T>& value)
    {
        m_type = EVariant::EVariantType::NODE_PTR;
        value_ptr = reinterpret_cast<intptr_t>(value.get());
    }

#ifdef _WIN32
    EVariant(intptr_t value);
#endif

    EVariant(const EVariant& value);
    EVariant(const EVariant& value, AsVariantTag);
    
    ~EVariant();

    EVariantType m_type;

    union 
    {
        int value_int;
        double value_double;
        bool value_bool;
        intptr_t value_ptr;
        long value_long;
    };

    //union
    //{
    //    EVec3* value_EVec3;
    //    EVec4* value_EVec4;
    //    EMatrix4x4* value_EMatrix4x4;
    //    EString* value_EString;
    //    intptr_t value_ptr;
    //};

    void clear();

    EVariant& operator=(int value);
    EVariant& operator=(long value);
    EVariant& operator=(double value);
    EVariant& operator=(bool value);
    EVariant& operator=(const EVec2& value);
    EVariant& operator=(const EVec3& value);
    EVariant& operator=(const EVec4& value);
    EVariant& operator=(const EColor& value);
    EVariant& operator=(const EMatrix4x4& value);
    EVariant& operator=(const char* value);
    EVariant& operator=(const EString& value);
    EVariant& operator=(const EIntList& value);
    EVariant& operator=(const EDoubleList& value);
    EVariant& operator=(const EStringList& value);
    EVariant& operator=(const EBoolList& value);
    EVariant& operator=(const EFileInfo& value);
    EVariant& operator=(const ENodeRef& value);
    EVariant& operator=(const ENodePtr& value);
    /**派生 ENodePtr 赋值版本(与上面的模板构造同理)。*/
    template <typename T,
              typename std::enable_if<std::is_convertible<T*, ENode*>::value, int>::type = 0>
    EVariant& operator=(const ESmartPtr<T>& value)
    {
        if (m_type != EVariant::EVariantType::NODE_PTR)
        {
            this->clear();
        }
        m_type = EVariant::EVariantType::NODE_PTR;
        value_ptr = reinterpret_cast<intptr_t>(value.get());
        return *this;
    }
#ifdef _WIN32
    EVariant& operator=(intptr_t value);
#endif
    EVariant& operator=(const EVariant& value);

    const int& to_int() const;
    int& to_int();

    const long& to_long() const;
    long& to_long();

    const double& to_double() const;
    double& to_double();

    const bool& to_bool() const;
    bool& to_bool();

    const EVec2& to_EVec2() const;
    EVec2& to_EVec2();

    const EVec3& to_EVec3() const;
    EVec3& to_EVec3();

    const EVec4& to_EVec4() const;
    EVec4& to_EVec4();

    const EColor& to_EColor() const;
    EColor& to_EColor();

    const EMatrix4x4& to_EMatrix4x4() const;
    EMatrix4x4& to_EMatrix4x4();

    const EString& to_EString() const;
    EString& to_EString();

    intptr_t to_intptr_t() const;

    const EVariant& to_EVariant() const;
    EVariant& to_EVariant();

    const EIntList& to_EIntList() const;
    EIntList& to_EIntList();

    const EDoubleList& to_EDoubleList() const;
    EDoubleList& to_EDoubleList();

    const EStringList& to_EStringList() const;
    EStringList& to_EStringList();

    const EBoolList& to_EBoolList() const;
    EBoolList& to_EBoolList();

    /**FILEINFO 取用(同 to_ENodeRef, 返回堆上 EFileInfo 对象的引用).*/
    const EFileInfo& to_EFileInfo() const;
    EFileInfo& to_EFileInfo();

    const ENodeRef& to_ENodeRef() const;
    ENodeRef& to_ENodeRef();

    /**获取节点裸指针(非 NODE_PTR 或为空时返回 nullptr)。*/
    ENode* to_ENode() const;
    /**由裸指针构造 ENodePtr 强引用(空→空; 非空→引用计数+1)。*/
    ENodePtr to_ENodePtr() const;

    /*just for debug*/
    EString getStrForDebug();

    EString getStrForDisplay();
};

#endif //E_VARIANT_H 
