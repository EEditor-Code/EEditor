#include "test_autogen.h"
#include "test_check.h"

#include <ENodeDemo.h>

#include <Node/ENodeMeta.h>
#include <Node/ENodeMetaProperty.h>

void testAutogen()
{
    // 构造 ENodeDemo 时，若 tree-sitter autogen 已生成，ENodeDemo_construct_autogen()
    // 会把类信息与 ui_ 属性写入 meta。
    ENodeDemo demo;
    ENodeMetaPtr meta = demo.getMeta();

    CHECK(meta != nullptr);
    if (!meta)
    {
        return;
    }

    CHECK(meta->getClassName() == "ENodeDemo");
    CHECK(meta->getPropertyCount() >= static_cast<size_t>(15));

    ENodeMetaPropertyPtr intProp = meta->getProperty("ui_testInt");
    CHECK(intProp != nullptr);
    if (intProp)
    {
        CHECK(intProp->typeName == "int");
        CHECK(intProp->groupName == "ENodeDemo");
    }

    ENodeMetaPropertyPtr enumProp = meta->getProperty("ui_testMode");
    CHECK(enumProp != nullptr);
    if (enumProp)
    {
        CHECK(enumProp->ifEnum);
        CHECK(enumProp->enumNames.size() == static_cast<size_t>(3));
    }

    // ENodeRef 属性: 反射按 EVariant 的 NODE_REF 类型通道生成(typeName = "ENodeRef"),
    // 目标类型由 ENodeRef 自身的 typeName(构造中设置)表示。
    ENodeMetaPropertyPtr refProp = meta->getProperty("ui_testRefNode");
    CHECK(refProp != nullptr);
    if (refProp)
    {
        CHECK(refProp->typeName == "ENodeRef");
    }

    ENodeMetaPropertyPtr demoRefProp = meta->getProperty("ui_testDemoPtr");
    CHECK(demoRefProp != nullptr);
    if (demoRefProp)
    {
        CHECK(demoRefProp->typeName == "ENodeRef");
    }

    // ENodeDemo 构造函数中设置的 ENodeRef 目标类型字符串
    CHECK(demo.ui_testRefNode.getTypeName() == "ENode");
    CHECK(demo.ui_testDemoPtr.getTypeName() == "ENodeDemo");

    ENodeMetaPropertyPtr variantProp = meta->getProperty("ui_testVariant");
    CHECK(variantProp != nullptr);
}
