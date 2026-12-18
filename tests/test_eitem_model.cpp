#include "test_eitem_model.h"
#include "test_check.h"

#include <Item/EItem.h>
#include <Item/EModel.h>
#include <Document/EDocument.h>

namespace
{

void testModelSetGet()
{
    EModelPtr model(new EModel());
    EItemPtr item = new EItem();

    CHECK(item->getModel() == nullptr);
    CHECK(model->getRefCount() == 1);

    item->setModel(model.get());
    CHECK(item->getModel() == model.get());
    CHECK(model->getRefCount() == 1);  // 裸指针不增加 model 引用计数

    item->setModel(nullptr);
    CHECK(item->getModel() == nullptr);
    CHECK(model->getRefCount() == 1);
}

void testAddChildWithoutModelClearsSubtree()
{
    EItemPtr parent = new EItem();
    EItemPtr child = new EItem();
    EItemPtr grandChild = new EItem();

    CHECK(child->addChild(grandChild));

    EModelPtr oldModel(new EModel());
    child->setModel(oldModel.get());
    grandChild->setModel(oldModel.get());

    CHECK(parent->addChild(child));

    CHECK(parent->getModel() == nullptr);
    CHECK(child->getModel() == nullptr);
    CHECK(grandChild->getModel() == nullptr);
    CHECK(oldModel->getRefCount() == 1);
}

void testAddChildWithModelPropagatesSubtree()
{
    EModelPtr model(new EModel());
    EItemPtr root = new EItem();
    root->setModel(model.get());

    EItemPtr child = new EItem();
    EItemPtr grandChild = new EItem();
    EItemPtr greatGrandChild = new EItem();
    CHECK(grandChild->addChild(greatGrandChild));
    CHECK(child->addChild(grandChild));

    CHECK(root->addChild(child));

    CHECK(root->getModel() == model.get());
    CHECK(child->getModel() == model.get());
    CHECK(grandChild->getModel() == model.get());
    CHECK(greatGrandChild->getModel() == model.get());
    CHECK(model->getRefCount() == 1);

    // 在非根节点上新增，仍然跟随同一个 model
    EItemPtr newChild = new EItem();
    EItemPtr newGrandChild = new EItem();
    CHECK(newChild->addChild(newGrandChild));
    CHECK(child->addChild(newChild));

    CHECK(newChild->getModel() == model.get());
    CHECK(newGrandChild->getModel() == model.get());
}

void testAddChildOverwritesOtherModel()
{
    EModelPtr oldModel(new EModel());
    EModelPtr newModel(new EModel());

    EItemPtr root = new EItem();
    root->setModel(newModel.get());

    EItemPtr child = new EItem();
    EItemPtr grandChild = new EItem();
    CHECK(child->addChild(grandChild));

    child->setModel(oldModel.get());
    grandChild->setModel(oldModel.get());
    CHECK(oldModel->getRefCount() == 1);

    CHECK(root->addChild(child));

    CHECK(child->getModel() == newModel.get());
    CHECK(grandChild->getModel() == newModel.get());
    CHECK(oldModel->getRefCount() == 1);
    CHECK(newModel->getRefCount() == 1);
}

void testModelRootLookup()
{
    EModelPtr model(new EModel());
    EItemPtr root = model->getRoot();

    CHECK(root != nullptr);
    CHECK(root->getName() == "Tree Root");
    CHECK(root->getModel() == model.get());

    EItemPtr child = new EItem();
    EItemPtr grandChild = new EItem();
    CHECK(child->addChild(grandChild));
    CHECK(root->addChild(child));

    CHECK(child->getModel() == model.get());
    CHECK(grandChild->getModel() == model.get());

    CHECK(model->getItemById(root->getId()) == root);
    CHECK(model->getItemById(child->getId()) == child);
    CHECK(model->getItemById(grandChild->getId()) == grandChild);
    CHECK(model->getItemById(-1) == nullptr);
}

void testDocumentTreeModel()
{
    EDocumentPtr document(new EDocument());
    EModelPtr treeModel = document->getTreeModel();

    CHECK(treeModel != nullptr);
    CHECK(treeModel->getRoot() != nullptr);
    CHECK(treeModel->getRoot()->getModel() == treeModel.get());

    EModelPtr replacement(new EModel());
    document->setTreeModel(replacement);

    CHECK(document->getTreeModel() == replacement);
    CHECK(replacement->getRoot() != nullptr);
    CHECK(replacement->getRoot()->getModel() == replacement.get());
}

void testOnAddChildDirect()
{
    EModelPtr model(new EModel());
    EItemPtr item = new EItem();
    EItemPtr child = new EItem();
    EItemPtr grandChild = new EItem();
    CHECK(child->addChild(grandChild));
    CHECK(item->addChild(child));

    model->OnAddChild(nullptr);  // 空输入安全

    model->OnAddChild(item.get());
    CHECK(item->getModel() == model.get());
    CHECK(child->getModel() == model.get());
    CHECK(grandChild->getModel() == model.get());
    CHECK(model->getRefCount() == 1);
}

void testAddChildFailuresDoNotChangeModel()
{
    EModelPtr model(new EModel());
    EModelPtr otherModel(new EModel());

    EItemPtr root = new EItem();
    root->setModel(model.get());

    // 空指针
    CHECK(!root->addChild(EItemPtr()));
    CHECK(root->getModel() == model.get());

    // 自引用
    CHECK(!root->addChild(root));
    CHECK(root->getModel() == model.get());

    // 重复挂载
    EItemPtr child = new EItem();
    CHECK(root->addChild(child));
    CHECK(child->getModel() == model.get());

    child->setModel(otherModel.get());
    CHECK(!root->addChild(child));
    CHECK(child->getModel() == otherModel.get());

    // 祖先环
    EItemPtr cycleRoot = new EItem();
    EItemPtr cycleChild = new EItem();
    EItemPtr cycleLeaf = new EItem();
    cycleRoot->setModel(model.get());
    CHECK(cycleRoot->addChild(cycleChild));
    CHECK(cycleChild->addChild(cycleLeaf));
    CHECK(cycleRoot->getModel() == model.get());
    CHECK(cycleChild->getModel() == model.get());
    CHECK(cycleLeaf->getModel() == model.get());

    CHECK(!cycleLeaf->addChild(cycleRoot));
    CHECK(cycleRoot->getModel() == model.get());
    CHECK(cycleChild->getModel() == model.get());
    CHECK(cycleLeaf->getModel() == model.get());
}

void testMultiParentSameModel()
{
    EModelPtr model(new EModel());

    EItemPtr parent1 = new EItem();
    EItemPtr parent2 = new EItem();
    EItemPtr child = new EItem();
    EItemPtr grandChild = new EItem();
    CHECK(child->addChild(grandChild));

    parent1->setModel(model.get());
    parent2->setModel(model.get());

    CHECK(parent1->addChild(child));
    CHECK(child->getModel() == model.get());
    CHECK(grandChild->getModel() == model.get());

    CHECK(parent2->addChild(child));
    CHECK(child->getParentCount() == 2);
    CHECK(child->getModel() == model.get());
    CHECK(grandChild->getModel() == model.get());
}

void testSelectionChanged()
{
    EModelPtr model(new EModel());
    EItemPtr itemA = new EItem();
    EItemPtr itemB = new EItem();
    CHECK(model->getRoot()->addChild(itemA));
    CHECK(model->getRoot()->addChild(itemB));

    CHECK(model->getSelectedItems().empty());
    CHECK(model->getLastSelection() == nullptr);

    model->OnSelectionChanged({itemA, itemB});
    CHECK(model->getSelectedItems().size() == 2);
    CHECK(model->getSelectedItems()[0] == itemA);
    CHECK(model->getSelectedItems()[1] == itemB);
    CHECK(model->getLastSelection() == itemB);

    model->OnSelectionChanged(std::vector<EItemPtr>());
    CHECK(model->getSelectedItems().empty());
    CHECK(model->getLastSelection() == nullptr);
}

} // namespace

void testEModel()
{
    testModelSetGet();
    testAddChildWithoutModelClearsSubtree();
    testAddChildWithModelPropagatesSubtree();
    testAddChildOverwritesOtherModel();
    testModelRootLookup();
    testDocumentTreeModel();
    testOnAddChildDirect();
    testAddChildFailuresDoNotChangeModel();
    testMultiParentSameModel();
    testSelectionChanged();
}
