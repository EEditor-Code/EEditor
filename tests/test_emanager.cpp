#include "test_emanager.h"
#include "test_check.h"

#include <cstdarg>
#include <string>

#include <Document/EManager.h>
#include <Node/ENode.h>
#include <Node/ENodeMeta.h>
#include <Node/ENodeMetaFunction.h>

namespace
{

class ManagerTestNode : public ENode
{
public:
    ManagerTestNode()
    {
        m_type = "ManagerTestNode";
        getOrCreatMeta()->setClassName("ManagerTestNode");
    }
};

class ManagerTestFactoryFun : public ENodeMetaFunction
{
protected:
    void callInternal(intptr_t nodePtr, ...) override
    {
        va_list args;
        va_start(args, nodePtr);
        EVariant* valueReturn = va_arg(args, EVariant*);

        ManagerTestNode* newNode = new ManagerTestNode();
        *valueReturn = reinterpret_cast<intptr_t>(newNode);

        va_end(args);
    }
};

ENodePtr createManagerTestType()
{
    ENodePtr type(new ENode());
    type->setName("ManagerTestNode");

    ENodeMetaPtr meta = type->getOrCreatMeta();
    meta->setClassName("ManagerTestNode");
    meta->setParentClassNames({"ENode", "Referenced"});

    ENodeMetaFunctionPtr factory(new ManagerTestFactoryFun());
    factory->setName("ManagerTestNode_Fun_factory");
    factory->setFunType(ENodeMetaFunction::FunType::CONSTRUCTOR);
    meta->addFunction(factory);

    return type;
}

void testSingletonAndRoots()
{
    EManager* manager = EManager::instance();
    CHECK(manager != nullptr);
    CHECK(EManager::instance() == manager);

    ENodePtr typeRoot = manager->getTypeRoot();
    CHECK(typeRoot != nullptr);
    CHECK(typeRoot->getName() == "TypeRoot");

    ENodePtr settingRoot = manager->getSettingRoot();
    CHECK(settingRoot != nullptr);
    CHECK(settingRoot->getName() == "Setting Root");

    ENodePtr uiRoot = manager->getUIRoot();
    CHECK(uiRoot != nullptr);
    CHECK(uiRoot->getName() == "UI Root");
}

void testAddToNodeTypeRoot()
{
    EManager* manager = EManager::instance();
    ENodePtr typeRoot = manager->getTypeRoot();

    const size_t before = typeRoot->getChildCount();
    ENodePtr type = createManagerTestType();
    manager->addToNodeTypeRoot(type);

    CHECK(typeRoot->getChildCount() == before + 1);
    CHECK(typeRoot->getChildIndex(type) >= 0);
}

void testNewNodeByTypeNode()
{
    EManager* manager = EManager::instance();
    ENodePtr type = createManagerTestType();

    ENodePtr item = manager->newNode(type);
    CHECK(item != nullptr);
    CHECK(item->getId() > 0);
    CHECK(item->getOrCreatMeta()->getClassName() == "ManagerTestNode");

    const EString expectedName =
        "ManagerTestNode_" + std::to_string(item->getId());
    CHECK(item->getName() == expectedName);

    CHECK(manager->newNode(ENodePtr()) == nullptr);

    ENodePtr missingFactoryType(new ENode());
    missingFactoryType->setName("ManagerTestNodeNoFactory");
    CHECK(manager->newNode(missingFactoryType) == nullptr);
}

void testNewNodeByName()
{
    EManager* manager = EManager::instance();
    ENodePtr type = createManagerTestType();
    manager->addToNodeTypeRoot(type);

    ENodePtr first = manager->newNode("ManagerTestNode");
    ENodePtr second = manager->newNode("ManagerTestNode");

    CHECK(first != nullptr);
    CHECK(second != nullptr);
    CHECK(first->getId() != second->getId());
    CHECK(first->getName() ==
          "ManagerTestNode_" + std::to_string(first->getId()));
    CHECK(second->getName() ==
          "ManagerTestNode_" + std::to_string(second->getId()));

    CHECK(manager->newNode("EManagerTestMissingType") == nullptr);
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

    ENodePtr type = createManagerTestType();
    manager->addToNodeTypeRoot(type);

    CHECK(manager->isTypeOf("ManagerTestNode", "ManagerTestNode"));
    CHECK(manager->isTypeOf("ManagerTestNode", "ENode"));
    CHECK(manager->isTypeOf("ManagerTestNode", "Referenced"));
    CHECK(!manager->isTypeOf("ManagerTestNode", "UnknownBase"));
    CHECK(!manager->isTypeOf("MissingType", "ENode"));
    CHECK(!manager->isTypeOf("", "ENode"));
    CHECK(!manager->isTypeOf("ManagerTestNode", ""));
}

} // namespace

void testEManager()
{
    testSingletonAndRoots();
    testAddToNodeTypeRoot();
    testNewNodeByTypeNode();
    testNewNodeByName();
    testDocuments();
    testNewDocumentDelegate();
    testSwitchDocumentDelegate();
    testCloseDocumentDelegate();
    testIsTypeOf();
}
