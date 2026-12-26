#include "test_enode_tree.h"
#include "test_check.h"

#include <climits>

#include <Node/ENode.h>

namespace
{

void testAddChildEdges()
{
    ESmartPtr<ENode> parent(new ENode());
    ESmartPtr<ENode> a(new ENode());
    ESmartPtr<ENode> b(new ENode());
    ESmartPtr<ENode> c(new ENode());

    CHECK(!parent->addChild(ENodePtr()));          // 空指针
    CHECK(parent->addChild(a));
    CHECK(parent->addChild(b));
    CHECK(parent->addChild(c));
    CHECK(parent->getChildCount() == 3);
    CHECK(parent->getChild(0) == a.get());
    CHECK(parent->getChild(1) == b.get());
    CHECK(parent->getChild(2) == c.get());

    // 重复挂载 / 自引用 / 祖先环
    CHECK(!parent->addChild(a));
    CHECK(!a->addChild(a));
    CHECK(!c->addChild(parent));

    // 删除后重新挂载（追加到末尾）
    CHECK(parent->removeChild(a));
    CHECK(parent->addChild(a));
    CHECK(parent->getChildCount() == 3);
    CHECK(parent->getChild(2) == a.get());

    // 多父：同一子项可挂到多个父项下
    ESmartPtr<ENode> p2(new ENode());
    CHECK(p2->addChild(a));
    CHECK(a->getParentCount() == 2);
}

void testInsertChild()
{
    ESmartPtr<ENode> parent(new ENode());
    ESmartPtr<ENode> a(new ENode());
    ESmartPtr<ENode> b(new ENode());
    ESmartPtr<ENode> c(new ENode());
    ESmartPtr<ENode> x(new ENode());
    ESmartPtr<ENode> y(new ENode());
    ESmartPtr<ENode> z(new ENode());

    CHECK(!parent->insertChild(0, ENodePtr()));    // 空指针

    CHECK(parent->insertChild(0, a));              // 空列表
    CHECK(parent->insertChild(2, b));              // 超界 -> 追加
    CHECK(parent->insertChild(2, c));              // 尾部: a,b,c
    CHECK(parent->getChildCount() == 3);
    CHECK(parent->getChild(0) == a.get());
    CHECK(parent->getChild(1) == b.get());
    CHECK(parent->getChild(2) == c.get());

    CHECK(parent->insertChild(1, x));              // 中间: a,x,b,c
    CHECK(parent->getChild(1) == x.get());
    CHECK(parent->getChild(2) == b.get());
    CHECK(parent->getChild(3) == c.get());

    CHECK(parent->insertChild(-5, y));             // 负数 -> 0: y,a,x,b,c
    CHECK(parent->getChild(0) == y.get());
    CHECK(parent->getChild(1) == a.get());

    CHECK(parent->insertChild(99, z));             // 超界 -> 末尾
    const int lastIndex = static_cast<int>(parent->getChildCount()) - 1;
    CHECK(parent->getChild(lastIndex) == z.get());

    // 重复插入 / 自引用 / 祖先环
    CHECK(!parent->insertChild(0, a));
    CHECK(!parent->insertChild(0, parent));

    ESmartPtr<ENode> grandparent(new ENode());
    ESmartPtr<ENode> child(new ENode());
    CHECK(grandparent->addChild(parent));
    CHECK(parent->addChild(child));
    CHECK(!child->insertChild(0, grandparent));

    // 父链同步
    CHECK(child->getParentCount() == 1);
    CHECK(parent->getParentCount() == 1);
}

void testFindChildren()
{
    ESmartPtr<ENode> parent(new ENode());
    ESmartPtr<ENode> a(new ENode());
    ESmartPtr<ENode> b(new ENode());
    ESmartPtr<ENode> c(new ENode());

    CHECK(!parent->getChild(0));                   // 空列表越界
    CHECK(!parent->getChild(-1));
    CHECK(!parent->getChild(99));

    CHECK(parent->addChild(a));
    CHECK(parent->addChild(b));
    CHECK(parent->addChild(c));

    CHECK(parent->getChildIndex(a) == 0);
    CHECK(parent->getChildIndex(b) == 1);
    CHECK(parent->getChildIndex(c) == 2);
    CHECK(parent->getChildIndex(ENodePtr()) == -1);

    ESmartPtr<ENode> notChild(new ENode());
    CHECK(parent->getChildIndex(notChild) == -1);

    CHECK(parent->insertChild(1, notChild));       // a,notChild,b,c
    CHECK(parent->getChildIndex(notChild) == 1);
    CHECK(parent->getChildIndex(b) == 2);

    // getChild 返回强引用：从父项删除后仍存活
    ESmartPtr<ENode> held = parent->getChild(0);
    CHECK(held == a.get());
    CHECK(parent->removeChild(held));
    CHECK(held.get() != nullptr);
    CHECK(held->getParentCount() == 0);
    CHECK(!parent->getChild(99));
}

void testParentQueries()
{
    ESmartPtr<ENode> p1(new ENode());
    ESmartPtr<ENode> p2(new ENode());
    ESmartPtr<ENode> child(new ENode());

    CHECK(child->getParentCount() == 0);
    CHECK(child->getParent(-1) == nullptr);
    CHECK(child->getParent(0) == nullptr);
    CHECK(child->getParentIndex(p1) == -1);
    CHECK(child->getParentIndex(ENodePtr()) == -1);

    CHECK(p1->addChild(child));
    CHECK(p2->addChild(child));
    CHECK(child->getParentCount() == 2);
    CHECK(child->getParent(0) == p1.get());
    CHECK(child->getParent(1) == p2.get());
    CHECK(child->getParentIndex(p1) == 0);
    CHECK(child->getParentIndex(p2) == 1);

    CHECK(p1->removeChild(child));
    CHECK(child->getParentCount() == 1);
    CHECK(child->getParent(0) == p2.get());
    CHECK(child->getParentIndex(p1) == -1);
}

void testRelationPredicates()
{
    ESmartPtr<ENode> gp(new ENode());
    ESmartPtr<ENode> p(new ENode());
    ESmartPtr<ENode> c(new ENode());
    ESmartPtr<ENode> other(new ENode());

    CHECK(gp->addChild(p));
    CHECK(p->addChild(c));

    CHECK(gp->isParentOf(p));
    CHECK(gp->isParentOf(c));                      // 传递性
    CHECK(!p->isParentOf(gp));
    CHECK(!other->isParentOf(c));

    CHECK(c->isChildOf(p));
    CHECK(c->isChildOf(gp));                       // 传递性
    CHECK(!gp->isChildOf(c));
    CHECK(!c->isChildOf(other));

    CHECK(!gp->isParentOf(ENodePtr()));
    CHECK(!c->isChildOf(ENodePtr()));

    CHECK(!p->isParentOf(p));
    CHECK(!p->isChildOf(p));
}

void testRemoveChildrenAll()
{
    ESmartPtr<ENode> parent(new ENode());
    CHECK(!parent->removeChildrenAll());           // 空列表

    ESmartPtr<ENode> a(new ENode());
    ESmartPtr<ENode> b(new ENode());
    ESmartPtr<ENode> c(new ENode());
    CHECK(parent->addChild(a));
    CHECK(parent->addChild(b));
    CHECK(parent->addChild(c));

    CHECK(parent->removeChildrenAll());
    CHECK(parent->getChildCount() == 0);
    CHECK(a->getParentCount() == 0);
    CHECK(b->getParentCount() == 0);
    CHECK(c->getParentCount() == 0);
    CHECK(a.get() != nullptr);                     // 外部引用仍有效
    CHECK(!parent->removeChildrenAll());           // 再次调用

    // 多父：只解除 parent 这一侧
    ESmartPtr<ENode> p1(new ENode());
    ESmartPtr<ENode> p2(new ENode());
    ESmartPtr<ENode> shared(new ENode());
    CHECK(p1->addChild(shared));
    CHECK(p2->addChild(shared));
    CHECK(p1->removeChildrenAll());
    CHECK(shared->getParentCount() == 1);
    CHECK(shared->getParentIndex(p2) == 0);
    CHECK(p2->getChildCount() == 1);

    // 清空后可继续挂载
    ESmartPtr<ENode> d(new ENode());
    CHECK(parent->addChild(d));
    CHECK(parent->getChildCount() == 1);
}

void testParentDestruction()
{
    ESmartPtr<ENode> parent(new ENode());
    ESmartPtr<ENode> child(new ENode());
    CHECK(parent->addChild(child));

    parent = nullptr;                        // 父项析构，子项因外部引用存活
    CHECK(child->getParentCount() == 0);     // 子项不再持有悬空父指针

    // 防环遍历不再触碰已释放的父节点
    ESmartPtr<ENode> other(new ENode());
    CHECK(child->addChild(other));
}

void testRemoveRange()
{
    ESmartPtr<ENode> parent(new ENode());
    ESmartPtr<ENode> a(new ENode());
    ESmartPtr<ENode> b(new ENode());
    ESmartPtr<ENode> c(new ENode());
    CHECK(parent->addChild(a));
    CHECK(parent->addChild(b));
    CHECK(parent->addChild(c));

    CHECK(!parent->removeChild(0, -1));     // 负数：不得 UB
    CHECK(!parent->removeChild(0, 0));      // 0 个：返回 false
    CHECK(!parent->removeChild(5, 1));      // 越界
    CHECK(parent->getChildCount() == 3);

    CHECK(parent->removeChild(1, INT_MAX)); // 极值钳制：删除 b、c
    CHECK(parent->getChildCount() == 1);
    CHECK(parent->getChild(0) == a.get());
    CHECK(b->getParentCount() == 0);
    CHECK(c->getParentCount() == 0);

    CHECK(parent->removeChild(0, 1));       // 正常删除
    CHECK(parent->getChildCount() == 0);
    CHECK(a->getParentCount() == 0);

    // 多父场景: 父子关系统一由父项 removeChild 维护
    ESmartPtr<ENode> p1(new ENode());
    ESmartPtr<ENode> p2(new ENode());
    ESmartPtr<ENode> sharedChild(new ENode());
    CHECK(p1->addChild(sharedChild));
    CHECK(p2->addChild(sharedChild));
    CHECK(sharedChild->getParentCount() == 2);
    CHECK(p1->removeChild(sharedChild));
    CHECK(p1->getChildCount() == 0);
    CHECK(sharedChild->getParentCount() == 1);
    CHECK(p2->removeChild(sharedChild));
    CHECK(p2->getChildCount() == 0);
    CHECK(sharedChild->getParentCount() == 0);
}

}

void testENodeTree()
{
    testAddChildEdges();
    testInsertChild();
    testFindChildren();
    testParentQueries();
    testRelationPredicates();
    testRemoveChildrenAll();
    testParentDestruction();
    testRemoveRange();
}
