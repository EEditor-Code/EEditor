#include "test_default_init.h"
#include "test_check.h"

#include <Node/ENode.h>
#include <Node/ENodeMeta.h>
#include <Node/ENodeMetaFunction.h>
#include <Node/ENodeMetaProperty.h>

void testDefaultInit()
{
    ENodeMetaFunction function;
    CHECK(function.getFunType() == ENodeMetaFunction::FREE);

    ENodeMetaProperty property;
    CHECK(property.m_owner == 0);

    ENode first;
    ENode second;
    CHECK(first.getId() != second.getId());
    CHECK(first.getId() >= 1);
    const int firstId = first.getId();
    first.setName("renamed");
    CHECK(first.getId() == firstId);
}
