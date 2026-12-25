#include "test_autogen.h"
#include "test_check.h"

#include <EItemDemo.h>

#include <Item/EItemMeta.h>
#include <Item/EItemMetaProperty.h>

void testAutogen()
{
    // 构造 EItemDemo 时，若 tree-sitter autogen 已生成，EItemDemo_construct_autogen()
    // 会把类信息与 ui_ 属性写入 meta。
    EItemDemo demo;
    EItemMetaPtr meta = demo.getMeta();

    CHECK(meta != nullptr);
    if (!meta)
    {
        return;
    }

    CHECK(meta->getClassName() == "EItemDemo");
    CHECK(meta->getPropertyCount() >= static_cast<size_t>(15));

    EItemMetaPropertyPtr intProp = meta->getProperty("ui_testInt");
    CHECK(intProp != nullptr);
    if (intProp)
    {
        CHECK(intProp->typeName == "int");
        CHECK(intProp->groupName == "EItemDemo");
    }

    EItemMetaPropertyPtr enumProp = meta->getProperty("ui_testMode");
    CHECK(enumProp != nullptr);
    if (enumProp)
    {
        CHECK(enumProp->ifEnum);
        CHECK(enumProp->enumNames.size() == static_cast<size_t>(3));
    }

    // EItemRef 属性: 反射按 EVariant 的 ITEM_REF 类型通道生成(typeName = "EItemRef"),
    // 目标类型由 EItemRef 自身的 typeName(构造中设置)表示。
    EItemMetaPropertyPtr refProp = meta->getProperty("ui_testRefItem");
    CHECK(refProp != nullptr);
    if (refProp)
    {
        CHECK(refProp->typeName == "EItemRef");
    }

    EItemMetaPropertyPtr demoRefProp = meta->getProperty("ui_testDemoPtr");
    CHECK(demoRefProp != nullptr);
    if (demoRefProp)
    {
        CHECK(demoRefProp->typeName == "EItemRef");
    }

    // EItemDemo 构造函数中设置的 EItemRef 目标类型字符串
    CHECK(demo.ui_testRefItem.getTypeName() == "EItem");
    CHECK(demo.ui_testDemoPtr.getTypeName() == "EItemDemo");

    EItemMetaPropertyPtr variantProp = meta->getProperty("ui_testVariant");
    CHECK(variantProp != nullptr);
}
