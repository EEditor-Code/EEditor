#include "test_emanager.h"
#include "test_check.h"

#include <cstdarg>
#include <string>

#include <Document/EManager.h>
#include <Item/EItem.h>
#include <Item/EItemMeta.h>
#include <Item/EItemMetaFunction.h>

namespace
{

class ManagerTestItem : public EItem
{
public:
    ManagerTestItem()
    {
        m_type = "ManagerTestItem";
        getOrCreatMeta()->setClassName("ManagerTestItem");
    }
};

class ManagerTestFactoryFun : public EItemMetaFunction
{
protected:
    void callInternal(intptr_t itemPtr, ...) override
    {
        va_list args;
        va_start(args, itemPtr);
        EVariant* valueReturn = va_arg(args, EVariant*);

        ManagerTestItem* newItem = new ManagerTestItem();
        *valueReturn = reinterpret_cast<intptr_t>(newItem);

        va_end(args);
    }
};

EItemPtr createManagerTestType()
{
    EItemPtr type(new EItem());
    type->setName("ManagerTestItem");

    EItemMetaPtr meta = type->getOrCreatMeta();
    meta->setClassName("ManagerTestItem");
    meta->setParentClassNames({"EItem", "Referenced"});

    EItemMetaFunctionPtr factory(new ManagerTestFactoryFun());
    factory->setName("ManagerTestItem_Fun_factory");
    factory->setFunType(EItemMetaFunction::FunType::CONSTRUCTOR);
    meta->addFunction(factory);

    return type;
}

void testSingletonAndRoots()
{
    EManager* manager = EManager::instance();
    CHECK(manager != nullptr);
    CHECK(EManager::instance() == manager);

    EItemPtr typeRoot = manager->getTypeRoot();
    CHECK(typeRoot != nullptr);
    CHECK(typeRoot->getName() == "TypeRoot");

    EItemPtr settingRoot = manager->getSettingRoot();
    CHECK(settingRoot != nullptr);
    CHECK(settingRoot->getName() == "Setting Root");

    EItemPtr uiRoot = manager->getUIRoot();
    CHECK(uiRoot != nullptr);
    CHECK(uiRoot->getName() == "UI Root");
}

void testAddToItemTypeRoot()
{
    EManager* manager = EManager::instance();
    EItemPtr typeRoot = manager->getTypeRoot();

    const size_t before = typeRoot->getChildCount();
    EItemPtr type = createManagerTestType();
    manager->addToItemTypeRoot(type);

    CHECK(typeRoot->getChildCount() == before + 1);
    CHECK(typeRoot->getChildIndex(type) >= 0);
}

void testNewItemByTypeNode()
{
    EManager* manager = EManager::instance();
    EItemPtr type = createManagerTestType();

    EItemPtr item = manager->newItem(type);
    CHECK(item != nullptr);
    CHECK(item->getId() > 0);
    CHECK(item->getOrCreatMeta()->getClassName() == "ManagerTestItem");

    const EString expectedName =
        "ManagerTestItem_" + std::to_string(item->getId());
    CHECK(item->getName() == expectedName);

    CHECK(manager->newItem(EItemPtr()) == nullptr);

    EItemPtr missingFactoryType(new EItem());
    missingFactoryType->setName("ManagerTestItemNoFactory");
    CHECK(manager->newItem(missingFactoryType) == nullptr);
}

void testNewItemByName()
{
    EManager* manager = EManager::instance();
    EItemPtr type = createManagerTestType();
    manager->addToItemTypeRoot(type);

    EItemPtr first = manager->newItem("ManagerTestItem");
    EItemPtr second = manager->newItem("ManagerTestItem");

    CHECK(first != nullptr);
    CHECK(second != nullptr);
    CHECK(first->getId() != second->getId());
    CHECK(first->getName() ==
          "ManagerTestItem_" + std::to_string(first->getId()));
    CHECK(second->getName() ==
          "ManagerTestItem_" + std::to_string(second->getId()));

    CHECK(manager->newItem("EManagerTestMissingType") == nullptr);
}

void testDocuments()
{
    EManager* manager = EManager::instance();
    EDocumentPtr previous = manager->getCurrentDocument();

    EDocumentPtr first = manager->newDocument();
    CHECK(first != nullptr);
    CHECK(first->getTreeModel() != nullptr);
    CHECK(manager->getCurrentDocument() == first);

    EDocumentPtr second = manager->newDocument();
    CHECK(second != nullptr);
    CHECK(second != first);
    CHECK(second->getTreeModel() != nullptr);
    CHECK(manager->getCurrentDocument() == second);

    manager->switchDocument(first);
    CHECK(manager->getCurrentDocument() == first);

    manager->switchDocument(EDocumentPtr());
    CHECK(manager->getCurrentDocument() == nullptr);

    manager->switchDocument(previous);
}

class NewDocumentListener
{
public:
    void onNewDocument(const EDocumentPtr& document)
    {
        ++count;
        lastDocument = document;
    }

    int count = 0;
    EDocumentPtr lastDocument;
};

void testNewDocumentDelegate()
{
    EManager* manager = EManager::instance();
    EDocumentPtr previous = manager->getCurrentDocument();

    NewDocumentListener listenerA;
    NewDocumentListener listenerB;
    const int idA = manager->registDelegateNewDocument(
        EBind<&NewDocumentListener::onNewDocument>(&listenerA));
    const int idB = manager->registDelegateNewDocument(
        EBind<&NewDocumentListener::onNewDocument>(&listenerB));

    EDocumentPtr first = manager->newDocument();
    CHECK(listenerA.count == 1);
    CHECK(listenerA.lastDocument == first);
    CHECK(listenerB.count == 1);
    CHECK(listenerB.lastDocument == first);
    CHECK(manager->getCurrentDocument() == first);

    manager->unregistDelegateNewDocument(idA);

    EDocumentPtr second = manager->newDocument();
    CHECK(listenerA.count == 1);
    CHECK(listenerA.lastDocument == first);
    CHECK(listenerB.count == 2);
    CHECK(listenerB.lastDocument == second);

    manager->unregistDelegateNewDocument(idB);
    manager->newDocument();
    CHECK(listenerB.count == 2);

    manager->switchDocument(previous);
}

void testSwitchDocumentDelegate()
{
    EManager* manager = EManager::instance();
    EDocumentPtr previous = manager->getCurrentDocument();

    EDocumentPtr first = manager->newDocument();
    EDocumentPtr second = manager->newDocument();
    manager->switchDocument(previous);

    NewDocumentListener listenerA;
    NewDocumentListener listenerB;
    const int idA = manager->registDelegateSwitchDocument(
        EBind<&NewDocumentListener::onNewDocument>(&listenerA));
    const int idB = manager->registDelegateSwitchDocument(
        EBind<&NewDocumentListener::onNewDocument>(&listenerB));

    manager->switchDocument(first);
    CHECK(listenerA.count == 1);
    CHECK(listenerA.lastDocument == first);
    CHECK(listenerB.count == 1);
    CHECK(listenerB.lastDocument == first);

    // 设置相同文档不触发切换事件。
    manager->switchDocument(first);
    CHECK(listenerA.count == 1);
    CHECK(listenerB.count == 1);

    manager->unregistDelegateSwitchDocument(idA);

    manager->switchDocument(second);
    CHECK(listenerA.count == 1);
    CHECK(listenerA.lastDocument == first);
    CHECK(listenerB.count == 2);
    CHECK(listenerB.lastDocument == second);

    manager->unregistDelegateSwitchDocument(idB);
    manager->switchDocument(previous);
    CHECK(listenerB.count == 2);

    manager->switchDocument(previous);
}

void testCloseDocumentDelegate()
{
    EManager* manager = EManager::instance();
    EDocumentPtr previous = manager->getCurrentDocument();

    EDocumentPtr first = manager->newDocument();
    manager->switchDocument(previous);

    NewDocumentListener listenerA;
    NewDocumentListener listenerB;
    const int idA = manager->registDelegateCloseDocument(
        EBind<&NewDocumentListener::onNewDocument>(&listenerA));
    const int idB = manager->registDelegateCloseDocument(
        EBind<&NewDocumentListener::onNewDocument>(&listenerB));

    manager->closeDocument(first);
    CHECK(listenerA.count == 1);
    CHECK(listenerA.lastDocument == first);
    CHECK(listenerB.count == 1);
    CHECK(listenerB.lastDocument == first);

    manager->unregistDelegateCloseDocument(idA);

    EDocumentPtr second = manager->newDocument();
    CHECK(manager->getCurrentDocument() == second);
    manager->closeDocument(second);
    // 关闭当前文档后当前文档被清空。
    CHECK(manager->getCurrentDocument() == nullptr);
    CHECK(listenerA.count == 1);
    CHECK(listenerA.lastDocument == first);
    CHECK(listenerB.count == 2);
    CHECK(listenerB.lastDocument == second);

    // 空文档不触发关闭事件。
    manager->closeDocument(EDocumentPtr());
    CHECK(listenerB.count == 2);

    manager->unregistDelegateCloseDocument(idB);

    EDocumentPtr third = manager->newDocument();
    manager->closeDocument(third);
    CHECK(listenerB.count == 2);

    manager->switchDocument(previous);
}

void testIsTypeOf()
{
    EManager* manager = EManager::instance();

    EItemPtr type = createManagerTestType();
    manager->addToItemTypeRoot(type);

    CHECK(manager->isTypeOf("ManagerTestItem", "ManagerTestItem"));
    CHECK(manager->isTypeOf("ManagerTestItem", "EItem"));
    CHECK(manager->isTypeOf("ManagerTestItem", "Referenced"));
    CHECK(!manager->isTypeOf("ManagerTestItem", "UnknownBase"));
    CHECK(!manager->isTypeOf("MissingType", "EItem"));
    CHECK(!manager->isTypeOf("", "EItem"));
    CHECK(!manager->isTypeOf("ManagerTestItem", ""));
}

} // namespace

void testEManager()
{
    testSingletonAndRoots();
    testAddToItemTypeRoot();
    testNewItemByTypeNode();
    testNewItemByName();
    testDocuments();
    testNewDocumentDelegate();
    testSwitchDocumentDelegate();
    testCloseDocumentDelegate();
    testIsTypeOf();
}
