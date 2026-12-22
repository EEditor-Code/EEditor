//Class: -----------
//EItem
//description=The base class that stores all useful information for ui. All other extended functions should inherit this class and build a wrap class type.
//parent=Referenced,
//Function: void EItem()ifPureVirtual=0 G:=
//
//Function: void ~EItem()ifPureVirtual=0 G:=
//
//int m_id G:EItem
//EString m_name G:EItem
//EString m_type G:EItem
//ifPureVirtual=false
//
#ifndef EITEM_AUTOGEN_HPP
#define EITEM_AUTOGEN_HPP

#include <ECommonDefines.h>
#include <Item/EItem.h>
#include <Item/EItemMeta.h>
#include <Item/EItemMetaProperty.h>

template<typename Tag, typename Tag::type M>
struct _AutogenAccessor {
    friend typename Tag::type _autogenGetMember(Tag) { return M; }
};

struct _Tag_EItem_m_id { using type = int EItem::*; };
int EItem::* _autogenGetMember(_Tag_EItem_m_id);
template struct _AutogenAccessor<_Tag_EItem_m_id, &EItem::m_id>;

struct _Tag_EItem_m_name { using type = EString EItem::*; };
EString EItem::* _autogenGetMember(_Tag_EItem_m_name);
template struct _AutogenAccessor<_Tag_EItem_m_name, &EItem::m_name>;

struct _Tag_EItem_m_type { using type = EString EItem::*; };
EString EItem::* _autogenGetMember(_Tag_EItem_m_type);
template struct _AutogenAccessor<_Tag_EItem_m_type, &EItem::m_type>;

/**class set property functions*/
inline void EItem_OnSet_m_id(intptr_t owner, const EVariant& value)
{
    EItem* itemSubPtr = (EItem*)owner;
    itemSubPtr->*_autogenGetMember(_Tag_EItem_m_id{}) = value.to_int();
}

/**class get property functions*/
inline void EItem_OnGet_m_id(intptr_t owner, EVariant& value)
{
    EItem* itemSubPtr = (EItem*)owner;
    value = itemSubPtr->*_autogenGetMember(_Tag_EItem_m_id{});
}

/**class set property functions*/
inline void EItem_OnSet_m_name(intptr_t owner, const EVariant& value)
{
    EItem* itemSubPtr = (EItem*)owner;
    itemSubPtr->*_autogenGetMember(_Tag_EItem_m_name{}) = value.to_EString();
}

/**class get property functions*/
inline void EItem_OnGet_m_name(intptr_t owner, EVariant& value)
{
    EItem* itemSubPtr = (EItem*)owner;
    value = itemSubPtr->*_autogenGetMember(_Tag_EItem_m_name{});
}

/**class set property functions*/
inline void EItem_OnSet_m_type(intptr_t owner, const EVariant& value)
{
    EItem* itemSubPtr = (EItem*)owner;
    itemSubPtr->*_autogenGetMember(_Tag_EItem_m_type{}) = value.to_EString();
}

/**class get property functions*/
inline void EItem_OnGet_m_type(intptr_t owner, EVariant& value)
{
    EItem* itemSubPtr = (EItem*)owner;
    value = itemSubPtr->*_autogenGetMember(_Tag_EItem_m_type{});
}

/**Merged construct function - creates/fills EItemMeta*/
inline void EItem_construct_autogen(EItem* itemPtr)
{
    EItemMetaPtr metaPtr = itemPtr->getMeta();
    if (!metaPtr)
    {
        metaPtr = new EItemMeta();
    }

    metaPtr->setClassName("EItem");
    metaPtr->setClassDescription("The base class that stores all useful information for ui. All other extended functions should inherit this class and build a wrap class type.");

    /**add properties to metaPtr*/

    /**property m_id*/
    {
        EItemMetaPropertyPtr prop = new EItemMetaProperty();
        prop->name = "m_id";
        prop->nameCN = "ID";
        prop->typeName = "int";
        prop->value = itemPtr->getId();
        prop->m_owner = (intptr_t)itemPtr;
        prop->m_funSetProperty = EItem_OnSet_m_id;
        prop->m_funGetProperty = EItem_OnGet_m_id;
        prop->ifEnum = false;
        //
        prop->description = "唯一 ID，构造时自动分配，对象生命周期内保持不变。";
        prop->descriptionEN = "Unique identifier, assigned automatically at construction and stable for the object's lifetime.";
        prop->ifReadOnly = true;
        prop->ifItemRef = false;
        prop->refClassName = "";
        prop->groupName = "EItem";
        prop->index = 1;

        metaPtr->addProperty(prop);
    }

    /**property m_name*/
    {
        EItemMetaPropertyPtr prop = new EItemMetaProperty();
        prop->name = "m_name";
        prop->nameCN = "名称";
        prop->typeName = "EString";
        prop->value = itemPtr->*_autogenGetMember(_Tag_EItem_m_name{});
        prop->m_owner = (intptr_t)itemPtr;
        prop->m_funSetProperty = EItem_OnSet_m_name;
        prop->m_funGetProperty = EItem_OnGet_m_name;
        prop->ifEnum = false;
        //
        prop->description = "项的名称(树列表与 UI 显示用)。";
        prop->descriptionEN = "Name of the item (shown in the tree and UI).";
        prop->ifReadOnly = false;
        prop->ifItemRef = false;
        prop->refClassName = "";
        prop->groupName = "EItem";
        prop->index = 2;

        metaPtr->addProperty(prop);
    }

    /**property m_type*/
    {
        EItemMetaPropertyPtr prop = new EItemMetaProperty();
        prop->name = "m_type";
        prop->nameCN = "类型";
        prop->typeName = "EString";
        prop->value = itemPtr->*_autogenGetMember(_Tag_EItem_m_type{});
        prop->m_owner = (intptr_t)itemPtr;
        prop->m_funSetProperty = EItem_OnSet_m_type;
        prop->m_funGetProperty = EItem_OnGet_m_type;
        prop->ifEnum = false;
        //
        prop->description = "类型名(由具体类在构造时写入, 外部不可设置)。";
        prop->descriptionEN = "Type name of this class, written by the concrete class; not settable from outside.";
        prop->ifReadOnly = true;
        prop->ifItemRef = false;
        prop->refClassName = "";
        prop->groupName = "EItem";
        prop->index = 3;

        metaPtr->addProperty(prop);
    }

    itemPtr->setMeta(metaPtr);
}

#endif // EITEM_AUTOGEN_HPP
