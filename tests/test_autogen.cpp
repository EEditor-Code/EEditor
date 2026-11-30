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

    EItemMetaPropertyPtr refProp = meta->getProperty("ui_testRefItem");
    CHECK(refProp != nullptr);
    if (refProp)
    {
        CHECK(refProp->ifItemRef);
        CHECK(refProp->refClassName == "EItem");
    }

    EItemMetaPropertyPtr variantProp = meta->getProperty("ui_testVariant");
    CHECK(variantProp != nullptr);
}
