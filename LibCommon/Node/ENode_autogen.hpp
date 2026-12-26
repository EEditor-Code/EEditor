//Class: -----------
//ENode
//description=The base class that stores all useful information for ui. All other extended functions should inherit this class and build a wrap class type.
//parent=Referenced,
//Function: void ENode()ifPureVirtual=0 G:=
//
//Function: void ~ENode()ifPureVirtual=0 G:=
//
//int m_id G:ENode
//EString m_name G:ENode
//EString m_type G:ENode
//ifPureVirtual=false
//
#ifndef ENODE_AUTOGEN_HPP
#define ENODE_AUTOGEN_HPP

#include <ECommonDefines.h>
#include <Node/ENode.h>
#include <Node/ENodeMeta.h>
#include <Node/ENodeMetaProperty.h>

template<typename Tag, typename Tag::type M>
struct _AutogenAccessor {
    friend typename Tag::type _autogenGetMember(Tag) { return M; }
};

struct _Tag_ENode_m_id { using type = int ENode::*; };
int ENode::* _autogenGetMember(_Tag_ENode_m_id);
template struct _AutogenAccessor<_Tag_ENode_m_id, &ENode::m_id>;

struct _Tag_ENode_m_name { using type = EString ENode::*; };
EString ENode::* _autogenGetMember(_Tag_ENode_m_name);
template struct _AutogenAccessor<_Tag_ENode_m_name, &ENode::m_name>;

struct _Tag_ENode_m_type { using type = EString ENode::*; };
EString ENode::* _autogenGetMember(_Tag_ENode_m_type);
template struct _AutogenAccessor<_Tag_ENode_m_type, &ENode::m_type>;

/**class set property functions*/
inline void ENode_OnSet_m_id(intptr_t owner, const EVariant& value)
{
    ENode* nodeSubPtr = (ENode*)owner;
    nodeSubPtr->*_autogenGetMember(_Tag_ENode_m_id{}) = value.to_int();
}

/**class get property functions*/
inline void ENode_OnGet_m_id(intptr_t owner, EVariant& value)
{
    ENode* nodeSubPtr = (ENode*)owner;
    value = nodeSubPtr->*_autogenGetMember(_Tag_ENode_m_id{});
}

/**class set property functions*/
inline void ENode_OnSet_m_name(intptr_t owner, const EVariant& value)
{
    ENode* nodeSubPtr = (ENode*)owner;
    nodeSubPtr->*_autogenGetMember(_Tag_ENode_m_name{}) = value.to_EString();
}

/**class get property functions*/
inline void ENode_OnGet_m_name(intptr_t owner, EVariant& value)
{
    ENode* nodeSubPtr = (ENode*)owner;
    value = nodeSubPtr->*_autogenGetMember(_Tag_ENode_m_name{});
}

/**class set property functions*/
inline void ENode_OnSet_m_type(intptr_t owner, const EVariant& value)
{
    ENode* nodeSubPtr = (ENode*)owner;
    nodeSubPtr->*_autogenGetMember(_Tag_ENode_m_type{}) = value.to_EString();
}

/**class get property functions*/
inline void ENode_OnGet_m_type(intptr_t owner, EVariant& value)
{
    ENode* nodeSubPtr = (ENode*)owner;
    value = nodeSubPtr->*_autogenGetMember(_Tag_ENode_m_type{});
}

/**Merged construct function - creates/fills ENodeMeta*/
inline void ENode_construct_autogen(ENode* nodePtr)
{
    ENodeMetaPtr metaPtr = nodePtr->getMeta();
    if (!metaPtr)
    {
        metaPtr = new ENodeMeta();
    }

    metaPtr->setClassName("ENode");
    metaPtr->setClassDescription("The base class that stores all useful information for ui. All other extended functions should inherit this class and build a wrap class type.");

    /**add properties to metaPtr*/

    /**property m_id*/
    {
        ENodeMetaPropertyPtr prop = new ENodeMetaProperty();
        prop->name = "m_id";
        prop->nameCN = "ID";
        prop->typeName = "int";
        prop->value = nodePtr->getId();
        prop->m_owner = (intptr_t)nodePtr;
        prop->m_funSetProperty = ENode_OnSet_m_id;
        prop->m_funGetProperty = ENode_OnGet_m_id;
        prop->ifEnum = false;
        //
        prop->description = "唯一 ID，构造时自动分配，对象生命周期内保持不变。";
        prop->descriptionEN = "Unique identifier, assigned automatically at construction and stable for the object's lifetime.";
        prop->ifReadOnly = true;
        prop->groupName = "ENode";
        prop->index = 1;

        metaPtr->addProperty(prop);
    }

    /**property m_name*/
    {
        ENodeMetaPropertyPtr prop = new ENodeMetaProperty();
        prop->name = "m_name";
        prop->nameCN = "名称";
        prop->typeName = "EString";
        prop->value = nodePtr->*_autogenGetMember(_Tag_ENode_m_name{});
        prop->m_owner = (intptr_t)nodePtr;
        prop->m_funSetProperty = ENode_OnSet_m_name;
        prop->m_funGetProperty = ENode_OnGet_m_name;
        prop->ifEnum = false;
        //
        prop->description = "项的名称(树列表与 UI 显示用)。";
        prop->descriptionEN = "Name of the item (shown in the tree and UI).";
        prop->ifReadOnly = false;
        prop->groupName = "ENode";
        prop->index = 2;

        metaPtr->addProperty(prop);
    }

    /**property m_type*/
    {
        ENodeMetaPropertyPtr prop = new ENodeMetaProperty();
        prop->name = "m_type";
        prop->nameCN = "类型";
        prop->typeName = "EString";
        prop->value = nodePtr->*_autogenGetMember(_Tag_ENode_m_type{});
        prop->m_owner = (intptr_t)nodePtr;
        prop->m_funSetProperty = ENode_OnSet_m_type;
        prop->m_funGetProperty = ENode_OnGet_m_type;
        prop->ifEnum = false;
        //
        prop->description = "类型名(由具体类在构造时写入, 外部不可设置)。";
        prop->descriptionEN = "Type name of this class, written by the concrete class; not settable from outside.";
        prop->ifReadOnly = true;
        prop->groupName = "ENode";
        prop->index = 3;

        metaPtr->addProperty(prop);
    }

    nodePtr->setMeta(metaPtr);
}

#endif // ENODE_AUTOGEN_HPP
