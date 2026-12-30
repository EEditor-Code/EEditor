#include "test_enode_model.h"
#include "test_check.h"

#include <Command/ECmdManager.h>
#include <Node/ENode.h>
#include <Node/EModel.h>
#include <Document/EDocument.h>

namespace
{

void testModelSetGet()
{
    EModelPtr model(new EModel());
    ENodePtr item = new ENode();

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
    ENodePtr parent = new ENode();
    ENodePtr child = new ENode();
    ENodePtr grandChild = new ENode();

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
    ENodePtr root = new ENode();
    root->setModel(model.get());

    ENodePtr child = new ENode();
    ENodePtr grandChild = new ENode();
    ENodePtr greatGrandChild = new ENode();
    CHECK(grandChild->addChild(greatGrandChild));
    CHECK(child->addChild(grandChild));

    CHECK(root->addChild(child));

    CHECK(root->getModel() == model.get());
    CHECK(child->getModel() == model.get());
    CHECK(grandChild->getModel() == model.get());
    CHECK(greatGrandChild->getModel() == model.get());
    CHECK(model->getRefCount() == 1);

    // 在非根节点上新增，仍然跟随同一个 model
    ENodePtr newChild = new ENode();
    ENodePtr newGrandChild = new ENode();
    CHECK(newChild->addChild(newGrandChild));
    CHECK(child->addChild(newChild));

    CHECK(newChild->getModel() == model.get());
    CHECK(newGrandChild->getModel() == model.get());
}

void testAddChildOverwritesOtherModel()
{
    EModelPtr oldModel(new EModel());
    EModelPtr newModel(new EModel());

    ENodePtr root = new ENode();
    root->setModel(newModel.get());

    ENodePtr child = new ENode();
    ENodePtr grandChild = new ENode();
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
    ENodePtr root = model->getRoot();

    CHECK(root != nullptr);
    CHECK(root->getName() == "Tree Root");
    CHECK(root->getModel() == model.get());

    ENodePtr child = new ENode();
    ENodePtr grandChild = new ENode();
    CHECK(child->addChild(grandChild));
    CHECK(root->addChild(child));

    CHECK(child->getModel() == model.get());
    CHECK(grandChild->getModel() == model.get());

    CHECK(model->getNodeById(root->getId()) == root);
    CHECK(model->getNodeById(child->getId()) == child);
    CHECK(model->getNodeById(grandChild->getId()) == grandChild);
    CHECK(model->getNodeById(-1) == nullptr);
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

void testSetModelRecursive()
{
    EModelPtr model(new EModel());
    ENodePtr item = new ENode();
    ENodePtr child = new ENode();
    ENodePtr grandChild = new ENode();
    CHECK(child->addChild(grandChild));
    CHECK(item->addChild(child));
    CHECK(item->getModel() == nullptr);
    CHECK(child->getModel() == nullptr);
    CHECK(grandChild->getModel() == nullptr);

    // 递归设置: item 及全部后代绑定到 model
    item->setModelRecursive(model.get());
    CHECK(item->getModel() == model.get());
    CHECK(child->getModel() == model.get());
    CHECK(grandChild->getModel() == model.get());
    CHECK(model->getRefCount() == 1);

    // ptr=nullptr: 递归清空
    item->setModelRecursive(nullptr);
    CHECK(item->getModel() == nullptr);
    CHECK(child->getModel() == nullptr);
    CHECK(grandChild->getModel() == nullptr);
}

void testInsertChildModelBinding()
{
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr a(new ENode());
    a->setName("A");
    ENodePtr b(new ENode());
    b->setName("B");
    ENodePtr grand(new ENode());
    grand->setName("Grand");
    CHECK(b->addChild(grand)); // b 无 model: grand model 为 null
    CHECK(b->getModel() == nullptr);
    CHECK(grand->getModel() == nullptr);

    // 插入下标 0: b 及后代绑定到父节点所属 model
    CHECK(root->insertChild(0, b));
    CHECK(root->getChildCount() == 1);
    CHECK(root->getChild(0).get() == b.get());
    CHECK(b->getModel() == model.get());
    CHECK(grand->getModel() == model.get());

    // 追加位置插入 a: 绑定 model 且顺序正确
    CHECK(root->insertChild(1, a));
    CHECK(root->getChildCount() == 2);
    CHECK(root->getChild(0).get() == b.get());
    CHECK(root->getChild(1).get() == a.get());
    CHECK(a->getModel() == model.get());

    // 无 model 父节点插入: 被插入子树原有 model 被递归清空
    EModelPtr otherModel(new EModel());
    ENodePtr detachedParent(new ENode());
    ENodePtr childWithModel(new ENode());
    ENodePtr grandWithModel(new ENode());
    CHECK(childWithModel->addChild(grandWithModel));
    childWithModel->setModelRecursive(otherModel.get());
    CHECK(childWithModel->getModel() == otherModel.get());
    CHECK(grandWithModel->getModel() == otherModel.get());
    CHECK(detachedParent->insertChild(0, childWithModel));
    CHECK(detachedParent->getChild(0).get() == childWithModel.get());
    CHECK(childWithModel->getModel() == nullptr);
    CHECK(grandWithModel->getModel() == nullptr);

    // 插入失败(重复挂载)不改 model
    ENodePtr dup(new ENode());
    CHECK(root->addChild(dup));
    dup->setModel(nullptr);
    CHECK(!root->insertChild(0, dup));
    CHECK(dup->getModel() == nullptr);
}

void testAddChildFailuresDoNotChangeModel()
{
    EModelPtr model(new EModel());
    EModelPtr otherModel(new EModel());

    ENodePtr root = new ENode();
    root->setModel(model.get());

    // 空指针
    CHECK(!root->addChild(ENodePtr()));
    CHECK(root->getModel() == model.get());

    // 自引用
    CHECK(!root->addChild(root));
    CHECK(root->getModel() == model.get());

    // 重复挂载
    ENodePtr child = new ENode();
    CHECK(root->addChild(child));
    CHECK(child->getModel() == model.get());

    child->setModel(otherModel.get());
    CHECK(!root->addChild(child));
    CHECK(child->getModel() == otherModel.get());

    // 祖先环
    ENodePtr cycleRoot = new ENode();
    ENodePtr cycleChild = new ENode();
    ENodePtr cycleLeaf = new ENode();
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

    ENodePtr parent1 = new ENode();
    ENodePtr parent2 = new ENode();
    ENodePtr child = new ENode();
    ENodePtr grandChild = new ENode();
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
    ENodePtr itemA = new ENode();
    ENodePtr itemB = new ENode();
    CHECK(model->getRoot()->addChild(itemA));
    CHECK(model->getRoot()->addChild(itemB));

    CHECK(model->getSelectedNodes().empty());
    CHECK(model->getLastSelection() == nullptr);

    model->OnSelectionChanged({itemA, itemB});
    CHECK(model->getSelectedNodes().size() == 2);
    CHECK(model->getSelectedNodes()[0] == itemA);
    CHECK(model->getSelectedNodes()[1] == itemB);
    CHECK(model->getLastSelection() == itemB);

    model->OnSelectionChanged(std::vector<ENodePtr>());
    CHECK(model->getSelectedNodes().empty());
    CHECK(model->getLastSelection() == nullptr);
}

void testDeleteSelectionWithSubNodesSiblings()
{
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr parentA = new ENode();
    ENodePtr parentB = new ENode();
    ENodePtr childA = new ENode();
    ENodePtr childB = new ENode();
    ENodePtr grandChild = new ENode();
    CHECK(root->addChild(parentA));
    CHECK(root->addChild(parentB));
    CHECK(parentA->addChild(childA));
    CHECK(parentA->addChild(childB));
    CHECK(childA->addChild(grandChild));

    // 公共父节点 = parentA，选中两个兄弟节点后整体从 parentA 移除。
    model->OnSelectionChanged({childA, childB});
    model->OnDeleteSelectionWithSubNodes();

    CHECK(parentA->getChildCount() == 0);
    CHECK(root->getChildCount() == 2);
    CHECK(childA->getParentCount() == 0);
    CHECK(childB->getParentCount() == 0);
    CHECK(model->getNodeById(childA->getId()) == nullptr);
    CHECK(model->getNodeById(childB->getId()) == nullptr);
    CHECK(model->getNodeById(grandChild->getId()) == nullptr);
    CHECK(model->getSelectedNodes().empty());
}

void testDeleteSelectionWithSubNodesMixedParents()
{
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr parentA = new ENode();
    ENodePtr parentB = new ENode();
    ENodePtr childA = new ENode();
    ENodePtr childB = new ENode();
    CHECK(root->addChild(parentA));
    CHECK(root->addChild(parentB));
    CHECK(parentA->addChild(childA));
    CHECK(parentB->addChild(childB));

    // 父节点不同：分别从各自父节点移除。
    model->OnSelectionChanged({childA, parentB});
    model->OnDeleteSelectionWithSubNodes();

    CHECK(root->getChildCount() == 1);
    CHECK(root->getChild(0) == parentA);
    CHECK(parentA->getChildCount() == 0);
    CHECK(childA->getParentCount() == 0);
    CHECK(parentB->getParentCount() == 0);
    CHECK(model->getNodeById(childB->getId()) == nullptr);
    CHECK(model->getSelectedNodes().empty());
}

void testDeleteSelectionWithSubNodesParentAndChild()
{
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr parent = new ENode();
    ENodePtr child = new ENode();
    ENodePtr leaf = new ENode();
    CHECK(root->addChild(parent));
    CHECK(parent->addChild(child));
    CHECK(child->addChild(leaf));

    // 同时选中父节点与子节点：整棵子树从树中脱离。
    model->OnSelectionChanged({parent, child});
    model->OnDeleteSelectionWithSubNodes();

    CHECK(root->getChildCount() == 0);
    CHECK(parent->getParentCount() == 0);
    CHECK(child->getParentCount() == 0);
    CHECK(model->getNodeById(parent->getId()) == nullptr);
    CHECK(model->getNodeById(child->getId()) == nullptr);
    CHECK(model->getNodeById(leaf->getId()) == nullptr);
    CHECK(model->getSelectedNodes().empty());
}

void testDeleteSelectionWithSubNodesGuards()
{
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr child = new ENode();
    CHECK(root->addChild(child));

    // 空选择安全
    model->OnDeleteSelectionWithSubNodes();
    CHECK(root->getChildCount() == 1);

    // 根节点无父节点，不会被移除
    model->OnSelectionChanged({root});
    model->OnDeleteSelectionWithSubNodes();
    CHECK(root->getChildCount() == 1);
    CHECK(model->getSelectedNodes().size() == 1);

    // 单个选中节点移除
    model->OnSelectionChanged({child});
    model->OnDeleteSelectionWithSubNodes();
    CHECK(root->getChildCount() == 0);
    CHECK(model->getSelectedNodes().empty());
}

void testDeleteSelectionShallowPromotesChildren()
{
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr first = new ENode();
    ENodePtr parent = new ENode();
    ENodePtr childA = new ENode();
    ENodePtr childB = new ENode();
    ENodePtr last = new ENode();
    CHECK(root->addChild(first));
    CHECK(root->addChild(parent));
    CHECK(root->addChild(last));
    CHECK(parent->addChild(childA));
    CHECK(parent->addChild(childB));

    model->OnSelectionChanged({parent});
    model->OnDeleteSelection();

    // parent 被删，直接子节点按原顺序提升到 parent 原索引位置。
    CHECK(root->getChildCount() == 4);
    CHECK(root->getChild(0) == first);
    CHECK(root->getChild(1) == childA);
    CHECK(root->getChild(2) == childB);
    CHECK(root->getChild(3) == last);
    CHECK(parent->getParentCount() == 0);
    CHECK(parent->getChildCount() == 0);
    CHECK(childA->getParentCount() == 1);
    CHECK(childA->getParent(0) == root.get());
    CHECK(childB->getParentCount() == 1);
    CHECK(childB->getParent(0) == root.get());
    CHECK(model->getNodeById(parent->getId()) == nullptr);
    CHECK(model->getSelectedNodes().empty());
}

void testDeleteSelectionShallowSiblings()
{
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr parent = new ENode();
    ENodePtr childA = new ENode();
    ENodePtr childB = new ENode();
    ENodePtr childC = new ENode();
    CHECK(root->addChild(parent));
    CHECK(parent->addChild(childA));
    CHECK(parent->addChild(childB));
    CHECK(parent->addChild(childC));

    // 只删除选中的两个兄弟节点，其余子节点保持原位。
    model->OnSelectionChanged({childA, childC});
    model->OnDeleteSelection();

    CHECK(parent->getChildCount() == 1);
    CHECK(parent->getChild(0) == childB);
    CHECK(childA->getParentCount() == 0);
    CHECK(childC->getParentCount() == 0);
    CHECK(model->getNodeById(childA->getId()) == nullptr);
    CHECK(model->getNodeById(childC->getId()) == nullptr);
    CHECK(model->getNodeById(childB->getId()) == childB);
    CHECK(model->getSelectedNodes().empty());
}

void testDeleteSelectionShallowParentAndChild()
{
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr parent = new ENode();
    ENodePtr child = new ENode();
    ENodePtr leaf = new ENode();
    CHECK(root->addChild(parent));
    CHECK(parent->addChild(child));
    CHECK(child->addChild(leaf));

    // 父子同选且乱序传入：先删祖先(提升 child)，再删 child(提升 leaf)。
    model->OnSelectionChanged({child, parent});
    model->OnDeleteSelection();

    CHECK(root->getChildCount() == 1);
    CHECK(root->getChild(0) == leaf);
    CHECK(parent->getParentCount() == 0);
    CHECK(child->getParentCount() == 0);
    CHECK(leaf->getParentCount() == 1);
    CHECK(leaf->getParent(0) == root.get());
    CHECK(model->getNodeById(parent->getId()) == nullptr);
    CHECK(model->getNodeById(child->getId()) == nullptr);
    CHECK(model->getNodeById(leaf->getId()) == leaf);
    CHECK(model->getSelectedNodes().empty());
}

void testDeleteSelectionShallowGuards()
{
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr child = new ENode();
    CHECK(root->addChild(child));

    // 空选择安全
    model->OnDeleteSelection();
    CHECK(root->getChildCount() == 1);

    // 根节点无父节点，不会被移除
    model->OnSelectionChanged({root});
    model->OnDeleteSelection();
    CHECK(root->getChildCount() == 1);
    CHECK(model->getSelectedNodes().size() == 1);

    // 仅选中叶子节点时直接删除
    model->OnSelectionChanged({child});
    model->OnDeleteSelection();
    CHECK(root->getChildCount() == 0);
    CHECK(child->getParentCount() == 0);
    CHECK(model->getSelectedNodes().empty());
}

void testChangeParentSingleNode()
{
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr parentA = new ENode();
    ENodePtr parentB = new ENode();
    ENodePtr node = new ENode();
    ENodePtr leaf = new ENode();
    CHECK(root->addChild(parentA));
    CHECK(root->addChild(parentB));
    CHECK(parentA->addChild(node));
    CHECK(node->addChild(leaf));

    model->OnSelectionChanged({node});
    model->OnChangeParentOfSelectin(parentB);

    CHECK(parentA->getChildCount() == 0);
    CHECK(parentB->getChildCount() == 1);
    CHECK(parentB->getChild(0) == node);
    CHECK(node->getParentCount() == 1);
    CHECK(node->getParent(0) == parentB.get());
    CHECK(node->getChildCount() == 1);
    CHECK(node->getChild(0) == leaf);
    CHECK(leaf->getParentCount() == 1);
    CHECK(leaf->getParent(0) == node.get());
    CHECK(model->getSelectedNodes().size() == 1);
    CHECK(model->getLastSelection() == node);
}

void testChangeParentCommonParentSiblings()
{
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr parentA = new ENode();
    ENodePtr parentB = new ENode();
    ENodePtr child1 = new ENode();
    ENodePtr child2 = new ENode();
    ENodePtr child3 = new ENode();
    CHECK(root->addChild(parentA));
    CHECK(root->addChild(parentB));
    CHECK(parentA->addChild(child1));
    CHECK(parentA->addChild(child2));
    CHECK(parentA->addChild(child3));

    // 共享公共父节点 parentA 的两个选中节点迁移到 parentB。
    model->OnSelectionChanged({child1, child3});
    model->OnChangeParentOfSelectin(parentB);

    CHECK(parentA->getChildCount() == 1);
    CHECK(parentA->getChild(0) == child2);
    CHECK(parentB->getChildCount() == 2);
    CHECK(parentB->getChild(0) == child1);
    CHECK(parentB->getChild(1) == child3);
    CHECK(child1->getParent(0) == parentB.get());
    CHECK(child3->getParent(0) == parentB.get());
    CHECK(child2->getParent(0) == parentA.get());
    CHECK(model->getSelectedNodes().size() == 2);
}

void testChangeParentMixedParents()
{
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr parentA = new ENode();
    ENodePtr parentB = new ENode();
    ENodePtr newParent = new ENode();
    ENodePtr nodeA = new ENode();
    ENodePtr nodeB = new ENode();
    CHECK(root->addChild(parentA));
    CHECK(root->addChild(parentB));
    CHECK(root->addChild(newParent));
    CHECK(parentA->addChild(nodeA));
    CHECK(parentB->addChild(nodeB));

    // 选中节点父节点不同：分别从各自旧父节点移除后挂到 newParent。
    model->OnSelectionChanged({nodeA, nodeB});
    model->OnChangeParentOfSelectin(newParent);

    CHECK(parentA->getChildCount() == 0);
    CHECK(parentB->getChildCount() == 0);
    CHECK(newParent->getChildCount() == 2);
    CHECK(newParent->getChild(0) == nodeA);
    CHECK(newParent->getChild(1) == nodeB);
    CHECK(nodeA->getParent(0) == newParent.get());
    CHECK(nodeB->getParent(0) == newParent.get());
}

void testChangeParentGuards()
{
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr parentA = new ENode();
    ENodePtr parentB = new ENode();
    ENodePtr node = new ENode();
    ENodePtr leaf = new ENode();
    CHECK(root->addChild(parentA));
    CHECK(root->addChild(parentB));
    CHECK(parentA->addChild(node));
    CHECK(node->addChild(leaf));

    // 空的新父节点：不变
    model->OnSelectionChanged({node});
    model->OnChangeParentOfSelectin(ENodePtr());
    CHECK(node->getParent(0) == parentA.get());

    // 新父节点为自己：不变
    model->OnChangeParentOfSelectin(node);
    CHECK(node->getParent(0) == parentA.get());
    CHECK(parentA->getChildCount() == 1);

    // 新父节点为自己的后代(会成环)：不变
    model->OnChangeParentOfSelectin(leaf);
    CHECK(node->getParent(0) == parentA.get());
    CHECK(parentA->getChildCount() == 1);
    CHECK(leaf->getParent(0) == node.get());

    // 新父节点与旧父节点相同：不变
    model->OnChangeParentOfSelectin(parentA);
    CHECK(node->getParent(0) == parentA.get());
    CHECK(parentA->getChildCount() == 1);

    // 根节点无父节点，不能被迁移
    model->OnSelectionChanged({root});
    model->OnChangeParentOfSelectin(parentB);
    CHECK(root->getParentCount() == 0);
    CHECK(root->getChildCount() == 2);
    CHECK(parentA->getChildCount() == 1);
}

void testChangeParentSelectionContainsNewParent()
{
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr parentA = new ENode();
    ENodePtr parentB = new ENode();
    ENodePtr target = new ENode();
    ENodePtr sibling = new ENode();
    ENodePtr childOfTarget = new ENode();
    CHECK(root->addChild(parentA));
    CHECK(root->addChild(parentB));
    CHECK(root->addChild(target));
    CHECK(root->addChild(sibling));
    CHECK(target->addChild(childOfTarget));

    // 选中集包含新父节点(最后选中)：其余不在新父节点下的节点迁移到它下面，新父节点自身不动。
    model->OnSelectionChanged({parentB, sibling, target});
    model->OnChangeParentOfSelectin(target);

    CHECK(target->getParent(0) == root.get());
    CHECK(target->getChildCount() == 3);
    CHECK(target->getChild(0) == childOfTarget);
    CHECK(target->getChild(1) == parentB);
    CHECK(target->getChild(2) == sibling);
    CHECK(parentB->getParent(0) == target.get());
    CHECK(sibling->getParent(0) == target.get());
    CHECK(childOfTarget->getParent(0) == target.get());
    CHECK(parentA->getParent(0) == root.get());
}

void testChangeParentNewParentDirectChildSkipped()
{
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr target = new ENode();
    ENodePtr directChild = new ENode();
    ENodePtr grandChild = new ENode();
    CHECK(root->addChild(target));
    CHECK(target->addChild(directChild));
    CHECK(directChild->addChild(grandChild));

    // 新父节点直接子节点不重复迁移；更深层选中后代会被提升到新父节点下。
    model->OnSelectionChanged({grandChild, directChild, target});
    model->OnChangeParentOfSelectin(target);

    CHECK(target->getChildCount() == 2);
    CHECK(target->getChild(0) == directChild);
    CHECK(target->getChild(1) == grandChild);
    CHECK(directChild->getChildCount() == 0);
    CHECK(grandChild->getParent(0) == target.get());
}

void testChangeParentAncestorOfNewParentSkipped()
{
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr ancestor = new ENode();
    ENodePtr target = new ENode();
    CHECK(root->addChild(ancestor));
    CHECK(ancestor->addChild(target));

    // 新父节点是选中祖先的后代：祖先被跳过，不发生成环迁移。
    model->OnSelectionChanged({ancestor, target});
    model->OnChangeParentOfSelectin(target);

    CHECK(root->getChildCount() == 1);
    CHECK(root->getChild(0) == ancestor);
    CHECK(ancestor->getChildCount() == 1);
    CHECK(ancestor->getChild(0) == target);
    CHECK(target->getParent(0) == ancestor.get());
}

void testChangeParentRootAsTarget()
{
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr branch = new ENode();
    ENodePtr leaf = new ENode();
    CHECK(root->addChild(branch));
    CHECK(branch->addChild(leaf));

    // 新父节点为根节点且根节点也在选中集中：根节点自身不动，其余节点迁到根节点下。
    model->OnSelectionChanged({leaf, root});
    model->OnChangeParentOfSelectin(root);

    CHECK(root->getChildCount() == 2);
    CHECK(root->getChild(0) == branch);
    CHECK(root->getChild(1) == leaf);
    CHECK(branch->getChildCount() == 0);
    CHECK(leaf->getParent(0) == root.get());
}

} // namespace

void testEModel()
{
    // 本组用例只测模型树结构, 抑制删除自动记录的撤销命令(命令记录由 test_ecmd_manager 验证)。
    ECmdSuppressScope suppressCmdRecording;
    testModelSetGet();
    testAddChildWithoutModelClearsSubtree();
    testAddChildWithModelPropagatesSubtree();
    testAddChildOverwritesOtherModel();
    testModelRootLookup();
    testDocumentTreeModel();
    testSetModelRecursive();
    testInsertChildModelBinding();
    testAddChildFailuresDoNotChangeModel();
    testMultiParentSameModel();
    testSelectionChanged();
    testDeleteSelectionWithSubNodesSiblings();
    testDeleteSelectionWithSubNodesMixedParents();
    testDeleteSelectionWithSubNodesParentAndChild();
    testDeleteSelectionWithSubNodesGuards();
    testDeleteSelectionShallowPromotesChildren();
    testDeleteSelectionShallowSiblings();
    testDeleteSelectionShallowParentAndChild();
    testDeleteSelectionShallowGuards();
    testChangeParentSingleNode();
    testChangeParentCommonParentSiblings();
    testChangeParentMixedParents();
    testChangeParentGuards();
    testChangeParentSelectionContainsNewParent();
    testChangeParentNewParentDirectChildSkipped();
    testChangeParentAncestorOfNewParentSkipped();
    testChangeParentRootAsTarget();
}
