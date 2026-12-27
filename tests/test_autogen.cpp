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
    ENodeMetaPropertyPtr refProp = meta->getProperty("ui_testNodeRef");
    CHECK(refProp != nullptr);
    if (refProp)
    {
        CHECK(refProp->typeName == "ENodeRef");
    }

    ENodeMetaPropertyPtr demoRefProp = meta->getProperty("ui_testDemoRef");
    CHECK(demoRefProp != nullptr);
    if (demoRefProp)
    {
        CHECK(demoRefProp->typeName == "ENodeRef");
    }

    // ENodeDemo 构造函数中设置的 ENodeRef 目标类型字符串
    CHECK(demo.ui_testNodeRef.getTypeName() == "ENode");
    CHECK(demo.ui_testDemoRef.getTypeName() == "ENodeDemo");

    // ENodePtr 属性: 反射按节点指针通道生成(typeName = "ENodePtr"),
    // 属性值经 EVariant 的 ENodePtr 接口存取(NODE_PTR); 默认空指针。
    ENodeMetaPropertyPtr nodePtrProp = meta->getProperty("ui_testNodePtr");
    CHECK(nodePtrProp != nullptr);
    if (nodePtrProp)
    {
        CHECK(nodePtrProp->typeName == "ENodePtr");
        CHECK(nodePtrProp->value.m_type == EVariant::NODE_PTR);
        CHECK(nodePtrProp->value.to_ENode() == demo.ui_testNodePtr.get());

        // OnGet: value = member → EVariant::operator=(const ENodePtr&)
        ENodePtr target(new ENode());
        demo.ui_testNodePtr = target;
        EVariant got;
        nodePtrProp->getPropertyValue(got);
        CHECK(got.m_type == EVariant::NODE_PTR);
        CHECK(got.to_ENode() == target.get());

        // OnSet: member = value.to_ENodePtr()
        nodePtrProp->setPropertyValue(EVariant(ENodePtr()));
        CHECK(demo.ui_testNodePtr.get() == nullptr);
        nodePtrProp->setPropertyValue(EVariant(target));
        CHECK(demo.ui_testNodePtr.get() == target.get());

        demo.ui_testNodePtr = nullptr;
    }

    // EFileInfo 属性: 反射按 EVariant 的 FILEINFO 值语义通道生成(typeName = "EFileInfo"),
    // 属性值/OnGet/OnSet 走 const EFileInfo& 接口(EFileInfo 按路径赋值)。
    ENodeMetaPropertyPtr fileProp = meta->getProperty("ui_testFileInfo");
    CHECK(fileProp != nullptr);
    if (fileProp)
    {
        CHECK(fileProp->typeName == "EFileInfo");
        CHECK(fileProp->value.m_type == EVariant::FILEINFO);
        CHECK(fileProp->value.to_EFileInfo().getFilePath()
              == "D:/tmp/ENodeDemoFile.txt");

        EFileInfo updated("D:/tmp/ENodeDemoFile_updated.txt");
        fileProp->setPropertyValue(EVariant(updated));
        CHECK(demo.ui_testFileInfo.getFilePath()
              == "D:/tmp/ENodeDemoFile_updated.txt");

        EVariant got;
        fileProp->getPropertyValue(got);
        CHECK(got.m_type == EVariant::FILEINFO);
        CHECK(got.to_EFileInfo().getFilePath()
              == "D:/tmp/ENodeDemoFile_updated.txt");
    }

    // EVariant 属性: 反射输出 typeName = "Variant", OnSet/OnGet 直接拷贝 EVariant
    ENodeMetaPropertyPtr variantProp = meta->getProperty("ui_testVariant");
    CHECK(variantProp != nullptr);
    if (variantProp)
    {
        CHECK(variantProp->typeName == "Variant");
        CHECK(variantProp->value.m_type == EVariant::EMPTY);

        demo.ui_testVariant = EVariant(42);
        EVariant gotVariant;
        variantProp->getPropertyValue(gotVariant);
        CHECK(gotVariant.m_type == EVariant::INT);
        CHECK(gotVariant.to_int() == 42);

        variantProp->setPropertyValue(EVariant(EString("abc")));
        CHECK(demo.ui_testVariant.m_type == EVariant::STRING);
        CHECK(demo.ui_testVariant.to_EString() == "abc");
    }
}
