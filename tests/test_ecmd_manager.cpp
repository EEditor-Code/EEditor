#include "test_ecmd_manager.h"
#include "test_check.h"

#include <initializer_list>
#include <string>
#include <type_traits>
#include <vector>

#include <Command/ECmd.h>
#include <Command/ECmdManager.h>
#include <Command/ECmdAddNode.h>
#include <Command/ECmdCopyNode.h>
#include <Command/ECmdCopyWithSubNodes.h>
#include <Command/ECmdDeleteNode.h>
#include <Command/ECmdDeleteWithSubNodes.h>
#include <Command/ECmdMoveNode.h>
#include <Document/EManager.h>
#include <Node/EModel.h>

namespace
{

// 记录每次 undo/redo 调用结果的共享记录器: 每个命令带自己的标签,
// 便于断言调用顺序与次数。
struct CommandRecorder
{
    std::vector<std::string> undoLog;
    std::vector<std::string> redoLog;
};

/**测试命令: 每次 undo/redo 把标签追加到共享记录器。*/
class RecordingCommand : public ECmd
{
public:
    RecordingCommand(CommandRecorder& recorder, const std::string& label,
                     const std::string& description)
        : m_recorder(recorder)
        , m_label(label)
        , m_description(description)
    {
    }

    void undo() override
    {
        m_recorder.undoLog.push_back(m_label);
    }

    void redo() override
    {
        m_recorder.redoLog.push_back(m_label);
    }

    EString getDescription() const override
    {
        return m_description;
    }

private:
    CommandRecorder& m_recorder;
    std::string m_label;
    std::string m_description;
};

/**另一个具体命令子类(不同虚表): 验证 Manager 的多态分派。*/
class CustomUndoRedoCommand : public ECmd
{
public:
    explicit CustomUndoRedoCommand(CommandRecorder& recorder)
        : m_recorder(recorder)
    {
    }

    void undo() override
    {
        m_recorder.undoLog.push_back("Custom");
    }

    void redo() override
    {
        m_recorder.redoLog.push_back("Custom");
    }

    EString getDescription() const override
    {
        return "Custom";
    }

private:
    CommandRecorder& m_recorder;
};

/**仅实现纯虚函数的最小命令: 用于验证基类默认描述与空实现。*/
class MinimalCommand : public ECmd
{
public:
    void undo() override {}
    void redo() override {}
};

ECmdPtr makeCommand(CommandRecorder& rec, const std::string& label)
{
    return ECmdPtr(new RecordingCommand(rec, label, "Cmd " + label));
}

bool logEquals(const std::vector<std::string>& actual,
               std::initializer_list<const char*> expected)
{
    if (actual.size() != expected.size())
    {
        return false;
    }
    size_t i = 0;
    for (const char* text : expected)
    {
        if (actual[i] != text)
        {
            return false;
        }
        ++i;
    }
    return true;
}

// ECmd 基类行为: 抽象性、默认描述、虚函数分派、引用计数。
void testECmdBasics()
{
    static_assert(std::is_abstract<ECmd>::value,
                  "ECmd must be abstract (undo/redo are pure virtual)");

    // 基类默认描述与最小实现
    MinimalCommand minimal;
    CHECK(minimal.getDescription() == "Command");
    minimal.undo();
    minimal.redo();

    CommandRecorder rec;
    ECmdPtr cmd(new RecordingCommand(rec, "A", "Add Node"));
    CHECK(cmd->getDescription() == "Add Node");
    CHECK(cmd->getRefCount() == 1);

    // 通过基类接口调用虚函数: 分派到子类实现
    cmd->undo();
    cmd->redo();
    cmd->undo();
    CHECK(logEquals(rec.undoLog, {"A", "A"}));
    CHECK(logEquals(rec.redoLog, {"A"}));
}

// 空栈场景: 单例、初始计数, undo/redo 在空栈上均为空操作。
void testManagerEmptyStacks()
{
    ECmdManager* mgr = ECmdManager::instance();
    CHECK(mgr != nullptr);
    CHECK(ECmdManager::instance() == mgr);

    mgr->clearHistory();
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 0);

    // 初始/清空后: undo 与 redo 都是空操作。
    mgr->undoOnce();
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 0);

    mgr->redoOnce();
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 0);

    mgr->printInfor();
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 0);
}

// 单命令: 入栈 → undo → redo 反复切换, 计数/虚函数调用/引用计数均正确;
// 空栈上的多余 undo/redo 为空操作。
void testSingleCommandUndoRedo()
{
    ECmdManager* mgr = ECmdManager::instance();
    mgr->clearHistory();

    CommandRecorder rec;
    ECmdPtr cmdA = makeCommand(rec, "A");
    ECmd* rawA = cmdA.get();

    mgr->pushECmd(cmdA);
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 0);
    // 进入 undo 栈后由命令栈和局部变量各持有一份引用。
    CHECK(rawA->getRefCount() == 2);
    CHECK(rec.undoLog.empty()); // pushECmd 只入栈, 不执行任何虚函数

    mgr->undoOnce();
    CHECK(logEquals(rec.undoLog, {"A"}));
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 1);
    CHECK(rawA->getRefCount() == 2);

    mgr->redoOnce();
    CHECK(logEquals(rec.redoLog, {"A"}));
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 0);
    CHECK(rawA->getRefCount() == 2);

    // 反复 undo/redo 交替: 每次均调用对应虚函数。
    mgr->undoOnce();
    mgr->redoOnce();
    CHECK(logEquals(rec.undoLog, {"A", "A"}));
    CHECK(logEquals(rec.redoLog, {"A", "A"}));

    // 第 3 次 undo 后撤销栈为空: 多余的 undo 为空操作, 不重复调用 undo()。
    mgr->undoOnce();
    mgr->undoOnce();
    CHECK(logEquals(rec.undoLog, {"A", "A", "A"}));
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 1);

    // 第 3 次 redo 后重做栈为空: 多余的 redo 为空操作。
    mgr->redoOnce();
    mgr->redoOnce();
    CHECK(logEquals(rec.redoLog, {"A", "A", "A"}));
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 0);

    mgr->clearHistory();
    CHECK(rawA->getRefCount() == 1);
}

// 多命令栈: undo 按后进先出顺序调用, redo 按原执行顺序恢复。
void testUndoRedoOrder()
{
    ECmdManager* mgr = ECmdManager::instance();
    mgr->clearHistory();

    CommandRecorder rec;
    ECmdPtr cmdA = makeCommand(rec, "A");
    ECmdPtr cmdB = makeCommand(rec, "B");
    ECmdPtr cmdC = makeCommand(rec, "C");
    mgr->pushECmd(cmdA);
    mgr->pushECmd(cmdB);
    mgr->pushECmd(cmdC);
    CHECK(mgr->getUndoCmdCount() == 3);
    CHECK(mgr->getRedoCmdCount() == 0);

    // 连续 undo: C → B → A(后进先出)。
    mgr->undoOnce();
    CHECK(logEquals(rec.undoLog, {"C"}));
    mgr->undoOnce();
    CHECK(logEquals(rec.undoLog, {"C", "B"}));
    mgr->undoOnce();
    CHECK(logEquals(rec.undoLog, {"C", "B", "A"}));
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 3);

    // 连续 redo: A → B → C(恢复原执行顺序)。
    mgr->redoOnce();
    CHECK(logEquals(rec.redoLog, {"A"}));
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 2);
    mgr->redoOnce();
    CHECK(logEquals(rec.redoLog, {"A", "B"}));
    mgr->redoOnce();
    CHECK(logEquals(rec.redoLog, {"A", "B", "C"}));
    CHECK(mgr->getUndoCmdCount() == 3);
    CHECK(mgr->getRedoCmdCount() == 0);

    // 再次全量撤销 → 全量重做: 顺序仍一致(验证 redo 栈的压入顺序)。
    mgr->undoOnce();
    mgr->undoOnce();
    mgr->undoOnce();
    CHECK(logEquals(rec.undoLog, {"C", "B", "A", "C", "B", "A"}));
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 3);

    mgr->redoOnce();
    mgr->redoOnce();
    mgr->redoOnce();
    CHECK(logEquals(rec.redoLog, {"A", "B", "C", "A", "B", "C"}));
    CHECK(mgr->getUndoCmdCount() == 3);
    CHECK(mgr->getRedoCmdCount() == 0);

    mgr->clearHistory();
}

// 交替 undo/redo: 命令在 undo/redo 栈之间来回移动, 计数与调用顺序始终一致。
void testInterleavedUndoRedo()
{
    ECmdManager* mgr = ECmdManager::instance();
    mgr->clearHistory();

    CommandRecorder rec;
    ECmdPtr cmdA = makeCommand(rec, "A");
    ECmdPtr cmdB = makeCommand(rec, "B");
    ECmdPtr cmdC = makeCommand(rec, "C");
    mgr->pushECmd(cmdA);
    mgr->pushECmd(cmdB);
    mgr->pushECmd(cmdC);

    mgr->undoOnce();   // undo C → (2,1)
    CHECK(logEquals(rec.undoLog, {"C"}));
    CHECK(mgr->getUndoCmdCount() == 2);
    CHECK(mgr->getRedoCmdCount() == 1);

    mgr->redoOnce();   // redo C → (3,0)
    CHECK(logEquals(rec.redoLog, {"C"}));
    CHECK(mgr->getUndoCmdCount() == 3);
    CHECK(mgr->getRedoCmdCount() == 0);

    mgr->undoOnce();   // undo C → (2,1)
    mgr->undoOnce();   // undo B → (1,2)
    CHECK(logEquals(rec.undoLog, {"C", "C", "B"}));
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 2);

    mgr->redoOnce();   // redo B → (2,1)
    CHECK(logEquals(rec.redoLog, {"C", "B"}));
    CHECK(mgr->getUndoCmdCount() == 2);
    CHECK(mgr->getRedoCmdCount() == 1);

    mgr->undoOnce();   // undo B → (1,2)
    mgr->undoOnce();   // undo A → (0,3)
    CHECK(logEquals(rec.undoLog, {"C", "C", "B", "B", "A"}));
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 3);

    mgr->redoOnce();   // redo A → (1,2)
    mgr->redoOnce();   // redo B → (2,1)
    mgr->redoOnce();   // redo C → (3,0)
    CHECK(logEquals(rec.redoLog, {"C", "B", "A", "B", "C"}));
    CHECK(mgr->getUndoCmdCount() == 3);
    CHECK(mgr->getRedoCmdCount() == 0);

    mgr->clearHistory();
}

// 撤销后产生新命令: redo 栈被清空, 被撤销的命令不可再重做。
void testPushAfterUndoClearsRedo()
{
    ECmdManager* mgr = ECmdManager::instance();
    mgr->clearHistory();

    CommandRecorder rec;
    ECmdPtr cmdA = makeCommand(rec, "A");
    ECmdPtr cmdB = makeCommand(rec, "B");
    ECmdPtr cmdC = makeCommand(rec, "C");
    ECmdPtr cmdD = makeCommand(rec, "D");
    mgr->pushECmd(cmdA);
    mgr->pushECmd(cmdB);
    mgr->pushECmd(cmdC);

    mgr->undoOnce();   // undo C → undo=2, redo=1
    mgr->undoOnce();   // undo B → undo=1, redo=2
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 2);

    // 撤销后 push 新命令: redo 栈应被清空, B/C 不可再重做。
    mgr->pushECmd(cmdD);
    CHECK(mgr->getUndoCmdCount() == 2);
    CHECK(mgr->getRedoCmdCount() == 0);

    mgr->redoOnce();
    CHECK(rec.redoLog.empty());
    CHECK(mgr->getUndoCmdCount() == 2);
    CHECK(mgr->getRedoCmdCount() == 0);

    // 后续 undo: D → A; 再 redo: A → D。
    mgr->undoOnce();
    mgr->undoOnce();
    CHECK(logEquals(rec.undoLog, {"C", "B", "D", "A"}));
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 2);

    mgr->redoOnce();
    mgr->redoOnce();
    CHECK(logEquals(rec.redoLog, {"A", "D"}));
    CHECK(mgr->getUndoCmdCount() == 2);
    CHECK(mgr->getRedoCmdCount() == 0);

    // B/C 已被丢弃在 redo 栈之外, 之后不会再被调用。
    mgr->undoOnce();
    mgr->undoOnce();
    mgr->undoOnce();
    mgr->redoOnce();
    mgr->redoOnce();
    CHECK(logEquals(rec.undoLog, {"C", "B", "D", "A", "D", "A"}));
    CHECK(logEquals(rec.redoLog, {"A", "D", "A", "D"}));

    mgr->clearHistory();
}

// 空命令入栈: 被忽略, 不影响 undo/redo 栈内容(不触发清空 redo 历史)。
void testPushNullCommand()
{
    ECmdManager* mgr = ECmdManager::instance();
    mgr->clearHistory();

    CommandRecorder rec;
    ECmdPtr cmdA = makeCommand(rec, "A");
    mgr->pushECmd(cmdA);
    mgr->undoOnce();
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 1);

    mgr->pushECmd(ECmdPtr());
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 1);

    // redo 栈内容仍可正常重做。
    mgr->redoOnce();
    CHECK(logEquals(rec.redoLog, {"A"}));
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 0);

    mgr->clearHistory();
}

// 不同具体命令子类混用: Manager 通过基类指针正确分派到各自的 undo/redo,
// 描述接口按子类重写返回。
void testMixedCommandTypes()
{
    ECmdManager* mgr = ECmdManager::instance();
    mgr->clearHistory();

    CommandRecorder rec;
    ECmdPtr cmdA = makeCommand(rec, "A");
    ECmdPtr custom(new CustomUndoRedoCommand(rec));
    CHECK(cmdA->getDescription() == "Cmd A");
    CHECK(custom->getDescription() == "Custom");

    mgr->pushECmd(cmdA);
    mgr->pushECmd(custom);

    mgr->undoOnce(); // custom
    CHECK(logEquals(rec.undoLog, {"Custom"}));
    mgr->undoOnce(); // A
    CHECK(logEquals(rec.undoLog, {"Custom", "A"}));

    mgr->redoOnce(); // A
    CHECK(logEquals(rec.redoLog, {"A"}));
    mgr->redoOnce(); // custom
    CHECK(logEquals(rec.redoLog, {"A", "Custom"}));
    CHECK(mgr->getUndoCmdCount() == 2);
    CHECK(mgr->getRedoCmdCount() == 0);

    mgr->clearHistory();
}

// 同一个命令实例多次入栈: 栈中各占一个槽位, 引用计数正确, undo/redo 按出现次数调用。
void testSameCommandPushedTwice()
{
    ECmdManager* mgr = ECmdManager::instance();
    mgr->clearHistory();

    CommandRecorder rec;
    ECmdPtr cmdA = makeCommand(rec, "A");
    ECmd* rawA = cmdA.get();
    mgr->pushECmd(cmdA);
    mgr->pushECmd(cmdA);
    CHECK(mgr->getUndoCmdCount() == 2);
    CHECK(rawA->getRefCount() == 3); // 局部 + 栈中两个槽位

    mgr->undoOnce();
    CHECK(logEquals(rec.undoLog, {"A"}));
    CHECK(rawA->getRefCount() == 3); // 局部 + undo 栈 1 + redo 栈 1
    mgr->undoOnce();
    CHECK(logEquals(rec.undoLog, {"A", "A"}));
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 2);
    CHECK(rawA->getRefCount() == 3);

    mgr->redoOnce();
    mgr->redoOnce();
    CHECK(logEquals(rec.redoLog, {"A", "A"}));
    CHECK(mgr->getUndoCmdCount() == 2);
    CHECK(mgr->getRedoCmdCount() == 0);

    mgr->clearHistory();
    CHECK(rawA->getRefCount() == 1);
}

// clearHistory(打开/新建文档时调用): 清空两个栈并释放命令引用, 之后可正常复用。
void testClearHistory()
{
    ECmdManager* mgr = ECmdManager::instance();
    mgr->clearHistory();

    CommandRecorder rec;
    ECmdPtr cmdA = makeCommand(rec, "A");
    ECmdPtr cmdB = makeCommand(rec, "B");
    mgr->pushECmd(cmdA);
    mgr->pushECmd(cmdB);
    mgr->undoOnce();
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 1);

    mgr->clearHistory();
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 0);
    // 栈中引用被释放, 只剩测试持有的局部引用。
    CHECK(cmdA->getRefCount() == 1);
    CHECK(cmdB->getRefCount() == 1);

    // 清空后 undo/redo 均为空操作。
    mgr->undoOnce();
    mgr->redoOnce();
    CHECK(logEquals(rec.undoLog, {"B"}));
    CHECK(rec.redoLog.empty());
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 0);

    // 清空后仍可正常使用。
    mgr->pushECmd(cmdA);
    mgr->undoOnce();
    mgr->redoOnce();
    CHECK(logEquals(rec.undoLog, {"B", "A"}));
    CHECK(logEquals(rec.redoLog, {"A"}));
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 0);

    mgr->clearHistory();
}

// ECmdAddNode: 追加/按索引插入、undo/redo 往返、model 绑定、失败场景。
void testECmdAddNode()
{
    ECmdManager* mgr = ECmdManager::instance();
    mgr->clearHistory();

    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr childA(new ENode());
    childA->setName("A");
    CHECK(root->addChild(childA));
    CHECK(childA->getModel() == model.get());

    // 默认 index=-1: 追加到父节点末尾
    ENodePtr nodeB(new ENode());
    nodeB->setName("B");
    ECmdAddNode addB(root, nodeB);
    CHECK(addB.getDescription() == "Add Node B");
    CHECK(root->getChildCount() == 1);

    addB.redo();
    CHECK(root->getChildCount() == 2);
    CHECK(root->getChild(1).get() == nodeB.get());
    CHECK(nodeB->getModel() == model.get());
    CHECK(nodeB->getParentCount() == 1);

    addB.undo();
    CHECK(root->getChildCount() == 1);
    CHECK(root->getChild(0).get() == childA.get());
    CHECK(nodeB->getParentCount() == 0);
    CHECK(nodeB->getModel() == nullptr); // 撤销后脱离模型
    CHECK(nodeB->getRefCount() >= 2);    // 命令与局部引用保活

    // redo 重新插回同一对象, 顺序与 model 绑定恢复
    addB.redo();
    CHECK(root->getChildCount() == 2);
    CHECK(root->getChild(1).get() == nodeB.get());
    CHECK(nodeB->getModel() == model.get());
    addB.undo();
    CHECK(root->getChildCount() == 1);

    // 指定 index=0: 插入到最前
    ECmdAddNode insertFront(root, nodeB, 0);
    insertFront.redo();
    CHECK(root->getChildCount() == 2);
    CHECK(root->getChild(0).get() == nodeB.get());
    CHECK(root->getChild(1).get() == childA.get());
    CHECK(nodeB->getModel() == model.get());
    insertFront.undo();
    CHECK(root->getChildCount() == 1);
    CHECK(root->getChild(0).get() == childA.get());
    CHECK(nodeB->getModel() == nullptr);

    // 空父节点/空节点: 不崩溃, 不改变树
    ECmdAddNode nullParent(ENodePtr(), nodeB);
    nullParent.redo();
    nullParent.undo();
    ECmdAddNode nullNode(root, ENodePtr());
    nullNode.redo();
    nullNode.undo();
    CHECK(root->getChildCount() == 1);

    // 重复添加: addChild 拒绝, 树结构不变
    CHECK(root->addChild(nodeB));
    ECmdAddNode duplicate(root, nodeB);
    duplicate.redo();
    CHECK(root->getChildCount() == 2);
    CHECK(root->getChild(0).get() == childA.get());
    CHECK(root->getChild(1).get() == nodeB.get());

    // 带子树节点插入: node 及后代一并绑定 model, undo 递归清空, redo 恢复
    ENodePtr nodeN(new ENode());
    nodeN->setName("N");
    ENodePtr nodeN1(new ENode());
    nodeN1->setName("N1");
    CHECK(nodeN->addChild(nodeN1));
    CHECK(nodeN1->getModel() == nullptr); // nodeN 无 model
    ECmdAddNode addN(root, nodeN, 0);
    addN.redo();
    CHECK(root->getChildCount() == 3);
    CHECK(root->getChild(0).get() == nodeN.get());
    CHECK(nodeN->getModel() == model.get());
    CHECK(nodeN1->getModel() == model.get());
    addN.undo();
    CHECK(root->getChildCount() == 2);
    CHECK(nodeN->getParentCount() == 0);
    CHECK(nodeN->getModel() == nullptr);
    CHECK(nodeN1->getModel() == nullptr); // 后代 model 递归清空
    CHECK(nodeN->getChildCount() == 1);   // 子树结构保留
    addN.redo();
    CHECK(root->getChild(0).get() == nodeN.get());
    CHECK(nodeN1->getModel() == model.get());
    addN.undo();

    mgr->clearHistory();
}

// ECmdDeleteNode(浅删): 直接子节点提升到原位置, undo 移回子节点并恢复节点。
void testECmdDeleteNode()
{
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr childA(new ENode());
    childA->setName("A");
    ENodePtr childB(new ENode());
    childB->setName("B");
    ENodePtr childC(new ENode());
    childC->setName("C");
    CHECK(root->addChild(childA));
    CHECK(root->addChild(childB));
    CHECK(root->addChild(childC));

    // B 带两个直接子节点 X、Y; 构造命令时快照直接子节点列表
    ENodePtr childX(new ENode());
    childX->setName("X");
    ENodePtr childY(new ENode());
    childY->setName("Y");
    CHECK(childB->addChild(childX));
    CHECK(childB->addChild(childY));
    CHECK(childX->getModel() == model.get());
    CHECK(childY->getModel() == model.get());

    ECmdDeleteNode delB(root, childB);
    CHECK(delB.getDescription() == "Delete Node B");

    // redo 浅删: root [A,X,Y,C]; B 脱离且子节点已提升
    delB.redo();
    CHECK(root->getChildCount() == 4);
    CHECK(root->getChild(0).get() == childA.get());
    CHECK(root->getChild(1).get() == childX.get());
    CHECK(root->getChild(2).get() == childY.get());
    CHECK(root->getChild(3).get() == childC.get());
    CHECK(childX->getParent(0) == root.get());
    CHECK(childY->getParent(0) == root.get());
    CHECK(childX->getModel() == model.get());
    CHECK(childY->getModel() == model.get());
    CHECK(childB->getParentCount() == 0);
    CHECK(childB->getChildCount() == 0);
    CHECK(childB->getModel() == nullptr);
    CHECK(childB->getRefCount() >= 2); // 命令与局部引用保活

    // undo: root [A,B,C]; B 恢复子节点 [X,Y] 与原顺序/model 绑定
    delB.undo();
    CHECK(root->getChildCount() == 3);
    CHECK(root->getChild(0).get() == childA.get());
    CHECK(root->getChild(1).get() == childB.get());
    CHECK(root->getChild(2).get() == childC.get());
    CHECK(childB->getChildCount() == 2);
    CHECK(childB->getChild(0).get() == childX.get());
    CHECK(childB->getChild(1).get() == childY.get());
    CHECK(childB->getModel() == model.get());
    CHECK(childX->getModel() == model.get());
    CHECK(childY->getModel() == model.get());
    CHECK(childX->getParent(0) == childB.get());
    CHECK(childY->getParent(0) == childB.get());

    // 再次 redo/undo 往返
    delB.redo();
    CHECK(root->getChildCount() == 4);
    CHECK(root->getChild(1).get() == childX.get());
    CHECK(root->getChild(2).get() == childY.get());
    CHECK(childB->getChildCount() == 0);
    CHECK(childB->getModel() == nullptr);
    delB.undo();
    CHECK(root->getChildCount() == 3);
    CHECK(root->getChild(1).get() == childB.get());
    CHECK(childB->getChildCount() == 2);

    // 重复 undo(节点已在父节点下): 安全无变化
    delB.undo();
    CHECK(root->getChildCount() == 3);
    CHECK(childB->getParentCount() == 1);

    // 叶子节点浅删: 无子节点可提升, 等价单节点移除/插回
    ECmdDeleteNode delC(root, childC);
    CHECK(delC.getDescription() == "Delete Node C");
    delC.redo();
    CHECK(root->getChildCount() == 2);
    CHECK(root->getChild(0).get() == childA.get());
    CHECK(root->getChild(1).get() == childB.get());
    CHECK(childC->getParentCount() == 0);
    CHECK(childC->getModel() == nullptr);
    delC.undo();
    CHECK(root->getChildCount() == 3);
    CHECK(root->getChild(2).get() == childC.get());
    CHECK(childC->getModel() == model.get());

    // 空父节点/空节点: 不崩溃, 不改变树
    ECmdDeleteNode nullParent(ENodePtr(), childB);
    nullParent.redo();
    nullParent.undo();
    ECmdDeleteNode nullNode(root, ENodePtr());
    nullNode.redo();
    nullNode.undo();
    CHECK(root->getChildCount() == 3);

    // 重复 redo(节点已不在父下): 安全失败, 不改变树
    delB.redo(); // 正常浅删: root [A,X,Y,C]
    CHECK(root->getChildCount() == 4);
    delB.redo(); // 第二次: 节点已不在父下, 不改变树
    CHECK(root->getChildCount() == 4);
    CHECK(root->getChild(1).get() == childX.get());

    // 描述: 无名称回退 "Delete Node"
    ENodePtr unnamed(new ENode());
    ECmdDeleteNode unnamedCmd(root, unnamed);
    CHECK(unnamedCmd.getDescription() == "Delete Node");
}

// ECmdDeleteWithSubNodes(深删): 删除节点及其子树, undo 整树恢复。
void testECmdDeleteWithSubNodes()
{
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr childA(new ENode());
    childA->setName("A");
    ENodePtr childB(new ENode());
    childB->setName("B");
    ENodePtr childC(new ENode());
    childC->setName("C");
    CHECK(root->addChild(childA));
    CHECK(root->addChild(childB));
    CHECK(root->addChild(childC));
    ENodePtr grand(new ENode());
    grand->setName("Grand");
    CHECK(childB->addChild(grand));
    CHECK(grand->getModel() == model.get());

    ECmdDeleteWithSubNodes delB(root, childB);
    CHECK(delB.getDescription() == "Delete With Sub Nodes B");

    // redo 深删: 节点连同子树脱离, 递归清 model 绑定
    delB.redo();
    CHECK(root->getChildCount() == 2);
    CHECK(root->getChild(0).get() == childA.get());
    CHECK(root->getChild(1).get() == childC.get());
    CHECK(childB->getParentCount() == 0);
    CHECK(childB->getChildCount() == 1);
    CHECK(childB->getChild(0).get() == grand.get());
    CHECK(childB->getModel() == nullptr);
    CHECK(grand->getModel() == nullptr);
    CHECK(childB->getRefCount() >= 2);

    // undo: 节点与原下标整树恢复
    delB.undo();
    CHECK(root->getChildCount() == 3);
    CHECK(root->getChild(0).get() == childA.get());
    CHECK(root->getChild(1).get() == childB.get());
    CHECK(root->getChild(2).get() == childC.get());
    CHECK(childB->getChildCount() == 1);
    CHECK(childB->getChild(0).get() == grand.get());
    CHECK(childB->getModel() == model.get());
    CHECK(grand->getModel() == model.get());

    // 再次 redo/undo 往返
    delB.redo();
    CHECK(root->getChildCount() == 2);
    CHECK(childB->getModel() == nullptr);
    CHECK(grand->getModel() == nullptr);
    delB.undo();
    CHECK(root->getChildCount() == 3);
    CHECK(root->getChild(1).get() == childB.get());
    CHECK(grand->getModel() == model.get());

    // 重复 undo(节点已在父节点下): 安全无变化
    delB.undo();
    CHECK(root->getChildCount() == 3);
    CHECK(childB->getParentCount() == 1);

    // 空父节点/空节点: 不崩溃, 不改变树
    ECmdDeleteWithSubNodes nullParent(ENodePtr(), childB);
    nullParent.redo();
    nullParent.undo();
    ECmdDeleteWithSubNodes nullNode(root, ENodePtr());
    nullNode.redo();
    nullNode.undo();
    CHECK(root->getChildCount() == 3);

    // 重复 redo(节点已不在父下): 安全失败, 不改变树
    delB.redo();
    CHECK(root->getChildCount() == 2);
    delB.redo();
    CHECK(root->getChildCount() == 2);
    CHECK(childB->getParentCount() == 0);

    // 描述: 无名称回退 "Delete With Sub Nodes"
    ENodePtr unnamed(new ENode());
    ECmdDeleteWithSubNodes unnamedCmd(root, unnamed);
    CHECK(unnamedCmd.getDescription() == "Delete With Sub Nodes");
}

// EModel 删除自动记录: 浅删/深删无论多选都只生成一个命令, 一次 undo/redo 恢复整次删除。
void testEModelDeleteRecordsSingleCmd()
{
    ECmdManager* mgr = ECmdManager::instance();

    // ---- 浅删: 多选两个带子节点的兄弟 ----
    {
        mgr->clearHistory();
        EModelPtr model(new EModel());
        ENodePtr root = model->getRoot();
        ENodePtr childA(new ENode());
        childA->setName("A");
        ENodePtr childB(new ENode());
        childB->setName("B");
        ENodePtr childC(new ENode());
        childC->setName("C");
        CHECK(root->addChild(childA));
        CHECK(root->addChild(childB));
        CHECK(root->addChild(childC));
        ENodePtr bx(new ENode());
        bx->setName("BX");
        ENodePtr by(new ENode());
        by->setName("BY");
        CHECK(childB->addChild(bx));
        CHECK(childB->addChild(by));
        ENodePtr cz(new ENode());
        cz->setName("CZ");
        CHECK(childC->addChild(cz));

        model->OnSelectionChanged({ childB, childC });
        model->OnDeleteSelection();

        CHECK(mgr->getUndoCmdCount() == 1); // 多选只产生一个命令
        CHECK(mgr->getRedoCmdCount() == 0);
        CHECK(root->getChildCount() == 4); // [A, BX, BY, CZ]
        CHECK(root->getChild(0).get() == childA.get());
        CHECK(root->getChild(1).get() == bx.get());
        CHECK(root->getChild(2).get() == by.get());
        CHECK(root->getChild(3).get() == cz.get());
        CHECK(childB->getParentCount() == 0);
        CHECK(childB->getChildCount() == 0);
        CHECK(childB->getModel() == nullptr);
        CHECK(childC->getParentCount() == 0);
        CHECK(childC->getChildCount() == 0);
        CHECK(childC->getModel() == nullptr);
        CHECK(bx->getModel() == model.get());
        CHECK(cz->getModel() == model.get());

        std::stack<ECmdPtr> undoStack = mgr->getUndoCmdStack();
        CHECK(!undoStack.empty());
        if (!undoStack.empty())
        {
            CHECK(undoStack.top()->getDescription() == "Delete 2 Nodes");
        }

        // 一次 undo 恢复全部
        mgr->undoOnce();
        CHECK(mgr->getUndoCmdCount() == 0);
        CHECK(mgr->getRedoCmdCount() == 1);
        CHECK(root->getChildCount() == 3);
        CHECK(root->getChild(0).get() == childA.get());
        CHECK(root->getChild(1).get() == childB.get());
        CHECK(root->getChild(2).get() == childC.get());
        CHECK(childB->getChildCount() == 2);
        CHECK(childB->getChild(0).get() == bx.get());
        CHECK(childB->getChild(1).get() == by.get());
        CHECK(childC->getChildCount() == 1);
        CHECK(childC->getChild(0).get() == cz.get());
        CHECK(childB->getModel() == model.get());
        CHECK(bx->getModel() == model.get());
        CHECK(cz->getModel() == model.get());

        // 一次 redo 再次删除全部
        mgr->redoOnce();
        CHECK(mgr->getUndoCmdCount() == 1);
        CHECK(root->getChildCount() == 4);
        CHECK(root->getChild(1).get() == bx.get());
        CHECK(root->getChild(3).get() == cz.get());
        CHECK(childB->getParentCount() == 0);
        CHECK(childC->getParentCount() == 0);
        mgr->clearHistory();
    }

    // ---- 浅删: 父子同时选中(祖先先删, 子节点提升后再删) ----
    {
        mgr->clearHistory();
        EModelPtr model(new EModel());
        ENodePtr root = model->getRoot();
        ENodePtr nodeA(new ENode());
        nodeA->setName("A");
        ENodePtr nodeC(new ENode());
        nodeC->setName("C");
        ENodePtr nodeD(new ENode());
        nodeD->setName("D");
        ENodePtr nodeE(new ENode());
        nodeE->setName("E");
        CHECK(root->addChild(nodeA));
        CHECK(nodeA->addChild(nodeC));
        CHECK(nodeC->addChild(nodeE));
        CHECK(nodeA->addChild(nodeD));

        model->OnSelectionChanged({ nodeA, nodeC });
        model->OnDeleteSelection();
        CHECK(mgr->getUndoCmdCount() == 1);
        CHECK(root->getChildCount() == 2); // [E, D]
        CHECK(root->getChild(0).get() == nodeE.get());
        CHECK(root->getChild(1).get() == nodeD.get());
        CHECK(nodeA->getParentCount() == 0);
        CHECK(nodeC->getParentCount() == 0);

        mgr->undoOnce();
        CHECK(root->getChildCount() == 1);
        CHECK(root->getChild(0).get() == nodeA.get());
        CHECK(nodeA->getChildCount() == 2);
        CHECK(nodeA->getChild(0).get() == nodeC.get());
        CHECK(nodeA->getChild(1).get() == nodeD.get());
        CHECK(nodeC->getChildCount() == 1);
        CHECK(nodeC->getChild(0).get() == nodeE.get());
        CHECK(nodeE->getModel() == model.get());
        mgr->clearHistory();
    }

    // ---- 深删: 多选跨父 ----
    {
        mgr->clearHistory();
        EModelPtr model(new EModel());
        ENodePtr root = model->getRoot();
        ENodePtr childA(new ENode());
        childA->setName("A");
        ENodePtr childB(new ENode());
        childB->setName("B");
        ENodePtr childC(new ENode());
        childC->setName("C");
        CHECK(root->addChild(childA));
        CHECK(root->addChild(childB));
        CHECK(root->addChild(childC));
        ENodePtr a1(new ENode());
        a1->setName("A1");
        ENodePtr b1(new ENode());
        b1->setName("B1");
        CHECK(childA->addChild(a1));
        CHECK(childB->addChild(b1));

        model->OnSelectionChanged({ childA, childB });
        model->OnDeleteSelectionWithSubNodes();
        CHECK(mgr->getUndoCmdCount() == 1);
        CHECK(root->getChildCount() == 1);
        CHECK(root->getChild(0).get() == childC.get());
        CHECK(childA->getParentCount() == 0);
        CHECK(childA->getChildCount() == 1);
        CHECK(childA->getChild(0).get() == a1.get());
        CHECK(childA->getModel() == nullptr);
        CHECK(a1->getModel() == nullptr);
        CHECK(childB->getParentCount() == 0);
        CHECK(childB->getChild(0).get() == b1.get());
        CHECK(childB->getModel() == nullptr);
        CHECK(b1->getModel() == nullptr);

        std::stack<ECmdPtr> undoStack = mgr->getUndoCmdStack();
        CHECK(!undoStack.empty());
        if (!undoStack.empty())
        {
            CHECK(undoStack.top()->getDescription()
                  == "Delete 2 Nodes With Sub Nodes");
        }

        mgr->undoOnce();
        CHECK(mgr->getUndoCmdCount() == 0);
        CHECK(root->getChildCount() == 3);
        CHECK(root->getChild(0).get() == childA.get());
        CHECK(root->getChild(1).get() == childB.get());
        CHECK(root->getChild(2).get() == childC.get());
        CHECK(childA->getChild(0).get() == a1.get());
        CHECK(a1->getModel() == model.get());
        CHECK(childB->getChild(0).get() == b1.get());
        CHECK(b1->getModel() == model.get());
        CHECK(childA->getModel() == model.get());

        mgr->redoOnce();
        CHECK(mgr->getUndoCmdCount() == 1);
        CHECK(root->getChildCount() == 1);
        CHECK(childA->getParentCount() == 0);
        CHECK(childA->getModel() == nullptr);
        CHECK(a1->getModel() == nullptr);
        mgr->clearHistory();
    }

    // ---- 浅删: 多选跨父 ----
    {
        mgr->clearHistory();
        EModelPtr model(new EModel());
        ENodePtr root = model->getRoot();
        ENodePtr p1(new ENode());
        p1->setName("P1");
        ENodePtr p2(new ENode());
        p2->setName("P2");
        CHECK(root->addChild(p1));
        CHECK(root->addChild(p2));
        ENodePtr a(new ENode());
        a->setName("A");
        ENodePtr x(new ENode());
        x->setName("X");
        ENodePtr a1(new ENode());
        a1->setName("A1");
        ENodePtr b(new ENode());
        b->setName("B");
        ENodePtr b1(new ENode());
        b1->setName("B1");
        CHECK(p1->addChild(a));
        CHECK(p1->addChild(x));
        CHECK(a->addChild(a1));
        CHECK(p2->addChild(b));
        CHECK(b->addChild(b1));

        model->OnSelectionChanged({ a, b });
        model->OnDeleteSelection();
        CHECK(mgr->getUndoCmdCount() == 1);
        CHECK(model->getSelectedNodes().empty());
        // P1: [A1, X]; P2: [B1]
        CHECK(p1->getChildCount() == 2);
        CHECK(p1->getChild(0).get() == a1.get());
        CHECK(p1->getChild(1).get() == x.get());
        CHECK(p2->getChildCount() == 1);
        CHECK(p2->getChild(0).get() == b1.get());
        CHECK(a->getParentCount() == 0);
        CHECK(b->getParentCount() == 0);
        CHECK(a1->getModel() == model.get());
        CHECK(b1->getModel() == model.get());

        mgr->undoOnce();
        CHECK(mgr->getUndoCmdCount() == 0);
        CHECK(p1->getChildCount() == 2);
        CHECK(p1->getChild(0).get() == a.get());
        CHECK(p1->getChild(1).get() == x.get());
        CHECK(a->getChildCount() == 1);
        CHECK(a->getChild(0).get() == a1.get());
        CHECK(p2->getChildCount() == 1);
        CHECK(p2->getChild(0).get() == b.get());
        CHECK(b->getChildCount() == 1);
        CHECK(b->getChild(0).get() == b1.get());
        CHECK(a->getModel() == model.get());
        CHECK(a1->getModel() == model.get());
        CHECK(b->getModel() == model.get());
        CHECK(b1->getModel() == model.get());
        mgr->clearHistory();
    }

    // ---- 深删: 多选跨父(走逐父移除分支) ----
    {
        mgr->clearHistory();
        EModelPtr model(new EModel());
        ENodePtr root = model->getRoot();
        ENodePtr p1(new ENode());
        p1->setName("P1");
        ENodePtr p2(new ENode());
        p2->setName("P2");
        CHECK(root->addChild(p1));
        CHECK(root->addChild(p2));
        ENodePtr a(new ENode());
        a->setName("A");
        ENodePtr a1(new ENode());
        a1->setName("A1");
        ENodePtr b(new ENode());
        b->setName("B");
        ENodePtr b1(new ENode());
        b1->setName("B1");
        CHECK(p1->addChild(a));
        CHECK(a->addChild(a1));
        CHECK(p2->addChild(b));
        CHECK(b->addChild(b1));

        model->OnSelectionChanged({ a, b });
        model->OnDeleteSelectionWithSubNodes();
        CHECK(mgr->getUndoCmdCount() == 1);
        CHECK(model->getSelectedNodes().empty());
        CHECK(p1->getChildCount() == 0);
        CHECK(p2->getChildCount() == 0);
        CHECK(a->getParentCount() == 0);
        CHECK(a->getChildCount() == 1);
        CHECK(a->getChild(0).get() == a1.get());
        CHECK(a->getModel() == nullptr);
        CHECK(a1->getModel() == nullptr);
        CHECK(b->getModel() == nullptr);
        CHECK(b1->getModel() == nullptr);

        mgr->undoOnce();
        CHECK(p1->getChildCount() == 1);
        CHECK(p1->getChild(0).get() == a.get());
        CHECK(a->getChild(0).get() == a1.get());
        CHECK(p2->getChildCount() == 1);
        CHECK(p2->getChild(0).get() == b.get());
        CHECK(b->getChild(0).get() == b1.get());
        CHECK(a->getModel() == model.get());
        CHECK(a1->getModel() == model.get());
        CHECK(b->getModel() == model.get());
        CHECK(b1->getModel() == model.get());
        mgr->clearHistory();
    }

    // ---- 深删: 父子同时选中 ----
    {
        mgr->clearHistory();
        EModelPtr model(new EModel());
        ENodePtr root = model->getRoot();
        ENodePtr nodeA(new ENode());
        nodeA->setName("A");
        ENodePtr nodeC(new ENode());
        nodeC->setName("C");
        ENodePtr nodeD(new ENode());
        nodeD->setName("D");
        ENodePtr nodeE(new ENode());
        nodeE->setName("E");
        CHECK(root->addChild(nodeA));
        CHECK(nodeA->addChild(nodeC));
        CHECK(nodeC->addChild(nodeE));
        CHECK(nodeA->addChild(nodeD));

        model->OnSelectionChanged({ nodeA, nodeC });
        model->OnDeleteSelectionWithSubNodes();
        CHECK(mgr->getUndoCmdCount() == 1);
        CHECK(root->getChildCount() == 0);
        CHECK(nodeA->getParentCount() == 0);
        CHECK(nodeC->getParentCount() == 0);
        CHECK(nodeA->getChildCount() == 1); // A 下保留 D
        CHECK(nodeA->getChild(0).get() == nodeD.get());
        CHECK(nodeC->getChildCount() == 1); // C 下保留 E
        CHECK(nodeC->getChild(0).get() == nodeE.get());
        CHECK(nodeA->getModel() == nullptr);
        CHECK(nodeD->getModel() == nullptr);
        CHECK(nodeC->getModel() == nullptr);
        CHECK(nodeE->getModel() == nullptr);

        mgr->undoOnce();
        CHECK(root->getChildCount() == 1);
        CHECK(root->getChild(0).get() == nodeA.get());
        CHECK(nodeA->getChildCount() == 2);
        CHECK(nodeA->getChild(0).get() == nodeC.get());
        CHECK(nodeA->getChild(1).get() == nodeD.get());
        CHECK(nodeC->getChildCount() == 1);
        CHECK(nodeC->getChild(0).get() == nodeE.get());
        CHECK(nodeA->getModel() == model.get());
        CHECK(nodeC->getModel() == model.get());
        CHECK(nodeD->getModel() == model.get());
        CHECK(nodeE->getModel() == model.get());
        mgr->clearHistory();
    }

    // ---- 选中包含根节点/空选择: 根节点跳过, 空选择不产生命令 ----
    {
        mgr->clearHistory();
        EModelPtr model(new EModel());
        ENodePtr root = model->getRoot();
        ENodePtr childA(new ENode());
        childA->setName("A");
        ENodePtr childB(new ENode());
        childB->setName("B");
        CHECK(root->addChild(childA));
        CHECK(root->addChild(childB));

        model->OnSelectionChanged({ root, childA });
        model->OnDeleteSelection();
        CHECK(mgr->getUndoCmdCount() == 1);
        CHECK(root->getChildCount() == 1);
        CHECK(root->getChild(0).get() == childB.get());
        mgr->undoOnce();
        CHECK(root->getChildCount() == 2);
        mgr->clearHistory();

        model->OnSelectionChanged({ root, childB });
        model->OnDeleteSelectionWithSubNodes();
        CHECK(mgr->getUndoCmdCount() == 1);
        CHECK(root->getChildCount() == 1);
        CHECK(root->getChild(0).get() == childA.get());
        mgr->undoOnce();
        CHECK(root->getChildCount() == 2);
        mgr->clearHistory();

        model->OnSelectionChanged({});
        model->OnDeleteSelection();
        model->OnDeleteSelectionWithSubNodes();
        CHECK(mgr->getUndoCmdCount() == 0);
    }

    // ---- 抑制期间删除不入栈 ----
    {
        mgr->clearHistory();
        EModelPtr model(new EModel());
        ENodePtr root = model->getRoot();
        ENodePtr child(new ENode());
        child->setName("SuppressedChild");
        CHECK(root->addChild(child));
        model->OnSelectionChanged({ child });
        {
            ECmdSuppressScope suppress;
            model->OnDeleteSelection();
        }
        CHECK(root->getChildCount() == 0);
        CHECK(mgr->getUndoCmdCount() == 0);

        // 深删抑制同样不入栈
        ENodePtr child2(new ENode());
        child2->setName("SuppressedChild2");
        CHECK(root->addChild(child2));
        model->OnSelectionChanged({ child2 });
        {
            ECmdSuppressScope suppress;
            model->OnDeleteSelectionWithSubNodes();
        }
        CHECK(root->getChildCount() == 0);
        CHECK(mgr->getUndoCmdCount() == 0);
        mgr->clearHistory();
    }
}

// ECmdMoveNode: 单节点/批量移动、undo/redo 恢复原父原下标、model 绑定、失败场景。
void testECmdMoveNode()
{
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr p1(new ENode());
    p1->setName("P1");
    ENodePtr p2(new ENode());
    p2->setName("P2");
    CHECK(root->addChild(p1));
    CHECK(root->addChild(p2));
    ENodePtr a(new ENode());
    a->setName("A");
    ENodePtr b(new ENode());
    b->setName("B");
    ENodePtr c(new ENode());
    c->setName("C");
    CHECK(p1->addChild(a));
    CHECK(p1->addChild(b));
    CHECK(p1->addChild(c));
    ENodePtr px(new ENode());
    px->setName("PX");
    CHECK(p2->addChild(px));
    ENodePtr a1(new ENode());
    a1->setName("A1");
    CHECK(a->addChild(a1));

    // 单条构造: A 从 P1(下标0) 移到 P2 末尾, 子树与 model 绑定保留
    ECmdMoveNode moveA(a, p2);
    CHECK(moveA.getDescription() == "Move Node A");
    moveA.redo();
    CHECK(p1->getChildCount() == 2); // [B,C]
    CHECK(p1->getChild(0).get() == b.get());
    CHECK(p1->getChild(1).get() == c.get());
    CHECK(p2->getChildCount() == 2); // [PX,A]
    CHECK(p2->getChild(1).get() == a.get());
    CHECK(a->getParent(0) == p2.get());
    CHECK(a->getChildCount() == 1);
    CHECK(a->getChild(0).get() == a1.get());
    CHECK(a->getModel() == model.get());
    CHECK(a1->getModel() == model.get());

    // undo 恢复原父与原下标
    moveA.undo();
    CHECK(p1->getChildCount() == 3);
    CHECK(p1->getChild(0).get() == a.get());
    CHECK(p1->getChild(1).get() == b.get());
    CHECK(p1->getChild(2).get() == c.get());
    CHECK(p2->getChildCount() == 1);
    CHECK(p2->getChild(0).get() == px.get());
    CHECK(a->getParent(0) == p1.get());
    CHECK(a->getModel() == model.get());
    CHECK(a1->getModel() == model.get());

    // 再次 redo/undo 往返
    moveA.redo();
    CHECK(p1->getChildCount() == 2);
    CHECK(p2->getChild(1).get() == a.get());
    moveA.undo();
    CHECK(p1->getChildCount() == 3);
    CHECK(p1->getChild(0).get() == a.get());

    // 批量条目: B、C 依次移动到 P2 末尾
    ECmdMoveNode::Entry eb;
    eb.node = b;
    eb.oldParent = p1;
    eb.oldIndex = 1;
    eb.newParent = p2;
    eb.newIndex = 1;
    ECmdMoveNode::Entry ec;
    ec.node = c;
    ec.oldParent = p1;
    ec.oldIndex = 1; // B 已移除后 C 的实际下标
    ec.newParent = p2;
    ec.newIndex = 2;
    ECmdMoveNode batch(std::vector<ECmdMoveNode::Entry>{ eb, ec });
    CHECK(batch.getDescription() == "Move 2 Nodes");
    batch.redo();
    CHECK(p1->getChildCount() == 1);
    CHECK(p1->getChild(0).get() == a.get());
    CHECK(p2->getChildCount() == 3);
    CHECK(p2->getChild(0).get() == px.get());
    CHECK(p2->getChild(1).get() == b.get());
    CHECK(p2->getChild(2).get() == c.get());
    CHECK(b->getModel() == model.get());
    CHECK(c->getModel() == model.get());
    batch.undo();
    CHECK(p1->getChildCount() == 3);
    CHECK(p1->getChild(0).get() == a.get());
    CHECK(p1->getChild(1).get() == b.get());
    CHECK(p1->getChild(2).get() == c.get());
    CHECK(p2->getChildCount() == 1);
    CHECK(p2->getChild(0).get() == px.get());

    // 空命令/空节点: 不崩溃
    ECmdMoveNode emptyCmd;
    CHECK(emptyCmd.getDescription() == "Move Node");
    emptyCmd.redo();
    emptyCmd.undo();
    ECmdMoveNode nullNode(ENodePtr(), p2);
    nullNode.redo();
    nullNode.undo();
    CHECK(p1->getChildCount() == 3);

    // 无名称节点描述回退
    ENodePtr unnamed(new ENode());
    CHECK(p1->addChild(unnamed));
    ECmdMoveNode unnamedCmd(unnamed, p2);
    CHECK(unnamedCmd.getDescription() == "Move Node");
}

// ECmdCopyNode: 副本插入/移除、undo/redo 往返、model 绑定、批量/失败/空场景。
void testECmdCopyNode()
{
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr a(new ENode());
    a->setName("A");
    CHECK(root->addChild(a));

    // 单条构造(未插入的副本): index<0 时追加到末尾
    ENodePtr copyA(new ENode());
    copyA->setName("A");
    ECmdCopyNode copyCmd(root, copyA);
    CHECK(copyCmd.getDescription() == "Copy Node A");
    copyCmd.redo();
    CHECK(root->getChildCount() == 2);
    CHECK(root->getChild(1).get() == copyA.get());
    CHECK(copyA->getModel() == model.get());
    CHECK(copyA->getParentCount() == 1);
    copyCmd.undo();
    CHECK(root->getChildCount() == 1);
    CHECK(copyA->getParentCount() == 0);
    CHECK(copyA->getModel() == nullptr);
    CHECK(copyA->getRefCount() >= 2); // 命令与局部引用保活
    copyCmd.redo();
    CHECK(root->getChildCount() == 2);
    CHECK(root->getChild(1).get() == copyA.get());
    CHECK(copyA->getModel() == model.get());

    // 重复 redo/undo 安全失败, 树不变
    copyCmd.redo();
    CHECK(root->getChildCount() == 2);
    copyCmd.undo();
    CHECK(root->getChildCount() == 1);
    copyCmd.undo();
    CHECK(root->getChildCount() == 1);

    // 批量条目: 两个副本插入到指定位置, undo 逆序移除, redo 按序恢复
    ENodePtr copyB(new ENode());
    copyB->setName("B");
    ENodePtr copyC(new ENode());
    copyC->setName("C");
    ECmdCopyNode::Entry eb;
    eb.parent = root;
    eb.node = copyB;
    eb.index = 1;
    ECmdCopyNode::Entry ec;
    ec.parent = root;
    ec.node = copyC;
    ec.index = 2;
    ECmdCopyNode batch(std::vector<ECmdCopyNode::Entry>{ eb, ec });
    CHECK(batch.getDescription() == "Copy 2 Nodes");
    batch.redo();
    CHECK(root->getChildCount() == 3);
    CHECK(root->getChild(0).get() == a.get());
    CHECK(root->getChild(1).get() == copyB.get());
    CHECK(root->getChild(2).get() == copyC.get());
    CHECK(copyB->getModel() == model.get());
    CHECK(copyC->getModel() == model.get());
    batch.undo();
    CHECK(root->getChildCount() == 1);
    CHECK(root->getChild(0).get() == a.get());
    CHECK(copyB->getModel() == nullptr);
    CHECK(copyC->getModel() == nullptr);
    batch.redo();
    CHECK(root->getChildCount() == 3);
    CHECK(root->getChild(1).get() == copyB.get());
    CHECK(root->getChild(2).get() == copyC.get());

    // 空命令/空节点: 不崩溃
    ECmdCopyNode emptyCmd;
    CHECK(emptyCmd.getDescription() == "Copy Node");
    emptyCmd.redo();
    emptyCmd.undo();
    ECmdCopyNode nullParent(ENodePtr(), copyA);
    nullParent.redo();
    nullParent.undo();
    ECmdCopyNode nullNode(root, ENodePtr());
    nullNode.redo();
    nullNode.undo();
    CHECK(root->getChildCount() == 3);

    // 无名称节点描述回退
    ENodePtr unnamed(new ENode());
    ECmdCopyNode unnamedCmd(root, unnamed);
    CHECK(unnamedCmd.getDescription() == "Copy Node");
}

// ECmdCopyWithSubNodes: 整棵副本子树插入/移除、undo/redo 递归 model 绑定、批量/失败场景。
void testECmdCopyWithSubNodes()
{
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr a(new ENode());
    a->setName("A");
    CHECK(root->addChild(a));

    // 单条构造: 副本根带子树(子树未绑定 model 直到插入)
    ENodePtr copyA(new ENode());
    copyA->setName("A");
    ENodePtr copyChild(new ENode());
    copyChild->setName("AC");
    CHECK(copyA->addChild(copyChild));
    CHECK(copyChild->getModel() == nullptr);
    ECmdCopyWithSubNodes copyCmd(root, copyA);
    CHECK(copyCmd.getDescription() == "Copy Sub Tree A");
    copyCmd.redo();
    CHECK(root->getChildCount() == 2);
    CHECK(root->getChild(1).get() == copyA.get());
    CHECK(copyA->getModel() == model.get());
    CHECK(copyChild->getModel() == model.get()); // 整棵子树递归绑定
    copyCmd.undo();
    CHECK(root->getChildCount() == 1);
    CHECK(copyA->getParentCount() == 0);
    CHECK(copyA->getModel() == nullptr);
    CHECK(copyChild->getModel() == nullptr); // 整棵子树递归清空
    CHECK(copyA->getChildCount() == 1);      // 子树结构保留
    copyCmd.redo();
    CHECK(root->getChild(1).get() == copyA.get());
    CHECK(copyChild->getModel() == model.get());

    // 重复 redo/undo 安全失败
    copyCmd.redo();
    CHECK(root->getChildCount() == 2);
    copyCmd.undo();
    CHECK(root->getChildCount() == 1);

    // 批量条目
    ENodePtr copyB(new ENode());
    copyB->setName("B");
    ENodePtr copyBC(new ENode());
    copyBC->setName("BC");
    CHECK(copyB->addChild(copyBC));
    ENodePtr copyC(new ENode());
    copyC->setName("C");
    ECmdCopyWithSubNodes::Entry eb;
    eb.parent = root;
    eb.node = copyB;
    eb.index = 1;
    ECmdCopyWithSubNodes::Entry ec;
    ec.parent = root;
    ec.node = copyC;
    ec.index = 2;
    ECmdCopyWithSubNodes batch(
        std::vector<ECmdCopyWithSubNodes::Entry>{ eb, ec });
    CHECK(batch.getDescription() == "Copy 2 Sub Trees");
    batch.redo();
    CHECK(root->getChildCount() == 3);
    CHECK(root->getChild(1).get() == copyB.get());
    CHECK(root->getChild(2).get() == copyC.get());
    CHECK(copyBC->getModel() == model.get());
    batch.undo();
    CHECK(root->getChildCount() == 1);
    CHECK(copyB->getModel() == nullptr);
    CHECK(copyBC->getModel() == nullptr);
    CHECK(copyC->getModel() == nullptr);
    batch.redo();
    CHECK(root->getChildCount() == 3);

    // 空命令/空节点
    ECmdCopyWithSubNodes emptyCmd;
    CHECK(emptyCmd.getDescription() == "Copy Sub Tree");
    emptyCmd.redo();
    emptyCmd.undo();
    ECmdCopyWithSubNodes nullParent(ENodePtr(), copyA);
    nullParent.redo();
    nullParent.undo();
    ECmdCopyWithSubNodes nullNode(root, ENodePtr());
    nullNode.redo();
    nullNode.undo();
    CHECK(root->getChildCount() == 3);

    // 无名称节点描述回退
    ENodePtr unnamed(new ENode());
    ECmdCopyWithSubNodes unnamedCmd(root, unnamed);
    CHECK(unnamedCmd.getDescription() == "Copy Sub Tree");
}

// EModel::OnChangeParentOfSelectin 自动记录单个移动命令(多选也只一个), 含守卫与抑制。
void testEModelMoveRecordsSingleCmd()
{
    ECmdManager* mgr = ECmdManager::instance();

    // ---- 单节点移动 ----
    {
        mgr->clearHistory();
        EModelPtr model(new EModel());
        ENodePtr root = model->getRoot();
        ENodePtr p1(new ENode());
        p1->setName("P1");
        ENodePtr p2(new ENode());
        p2->setName("P2");
        CHECK(root->addChild(p1));
        CHECK(root->addChild(p2));
        ENodePtr a(new ENode());
        a->setName("A");
        ENodePtr b(new ENode());
        b->setName("B");
        CHECK(p1->addChild(a));
        CHECK(p1->addChild(b));
        ENodePtr y(new ENode());
        y->setName("Y");
        CHECK(p2->addChild(y));

        model->OnSelectionChanged({ b });
        model->OnChangeParentOfSelectin(p2);
        CHECK(mgr->getUndoCmdCount() == 1);
        CHECK(p1->getChildCount() == 1);
        CHECK(p1->getChild(0).get() == a.get());
        CHECK(p2->getChildCount() == 2);
        CHECK(p2->getChild(0).get() == y.get());
        CHECK(p2->getChild(1).get() == b.get());
        CHECK(b->getModel() == model.get());

        std::stack<ECmdPtr> undoStack = mgr->getUndoCmdStack();
        CHECK(!undoStack.empty());
        if (!undoStack.empty())
        {
            CHECK(undoStack.top()->getDescription() == "Move Node B");
        }

        mgr->undoOnce();
        CHECK(p1->getChildCount() == 2);
        CHECK(p1->getChild(0).get() == a.get());
        CHECK(p1->getChild(1).get() == b.get());
        CHECK(p2->getChildCount() == 1);
        CHECK(b->getModel() == model.get());
        mgr->redoOnce();
        CHECK(p1->getChildCount() == 1);
        CHECK(p2->getChild(1).get() == b.get());
        mgr->clearHistory();
    }

    // ---- 多选同父兄弟移动 ----
    {
        mgr->clearHistory();
        EModelPtr model(new EModel());
        ENodePtr root = model->getRoot();
        ENodePtr p1(new ENode());
        p1->setName("P1");
        ENodePtr p2(new ENode());
        p2->setName("P2");
        CHECK(root->addChild(p1));
        CHECK(root->addChild(p2));
        ENodePtr a(new ENode());
        a->setName("A");
        ENodePtr b(new ENode());
        b->setName("B");
        ENodePtr c(new ENode());
        c->setName("C");
        CHECK(p1->addChild(a));
        CHECK(p1->addChild(b));
        CHECK(p1->addChild(c));
        ENodePtr y(new ENode());
        y->setName("Y");
        CHECK(p2->addChild(y));

        model->OnSelectionChanged({ a, c });
        model->OnChangeParentOfSelectin(p2);
        CHECK(mgr->getUndoCmdCount() == 1);
        CHECK(p1->getChildCount() == 1);
        CHECK(p1->getChild(0).get() == b.get());
        CHECK(p2->getChildCount() == 3);
        CHECK(p2->getChild(0).get() == y.get());
        CHECK(p2->getChild(1).get() == a.get());
        CHECK(p2->getChild(2).get() == c.get());

        std::stack<ECmdPtr> undoStack = mgr->getUndoCmdStack();
        CHECK(!undoStack.empty());
        if (!undoStack.empty())
        {
            CHECK(undoStack.top()->getDescription() == "Move 2 Nodes");
        }

        mgr->undoOnce();
        CHECK(p1->getChildCount() == 3);
        CHECK(p1->getChild(0).get() == a.get());
        CHECK(p1->getChild(1).get() == b.get());
        CHECK(p1->getChild(2).get() == c.get());
        CHECK(p2->getChildCount() == 1);
        CHECK(a->getModel() == model.get());
        CHECK(c->getModel() == model.get());

        mgr->redoOnce();
        CHECK(p1->getChildCount() == 1);
        CHECK(p2->getChild(2).get() == c.get());
        mgr->clearHistory();
    }

    // ---- 多选跨父移动到同一新父 ----
    {
        mgr->clearHistory();
        EModelPtr model(new EModel());
        ENodePtr root = model->getRoot();
        ENodePtr p1(new ENode());
        p1->setName("P1");
        ENodePtr p2(new ENode());
        p2->setName("P2");
        ENodePtr p3(new ENode());
        p3->setName("P3");
        CHECK(root->addChild(p1));
        CHECK(root->addChild(p2));
        CHECK(root->addChild(p3));
        ENodePtr a(new ENode());
        a->setName("A");
        ENodePtr b(new ENode());
        b->setName("B");
        ENodePtr y(new ENode());
        y->setName("Y");
        CHECK(p1->addChild(a));
        CHECK(p2->addChild(b));
        CHECK(p3->addChild(y));

        model->OnSelectionChanged({ a, b });
        model->OnChangeParentOfSelectin(p3);
        CHECK(mgr->getUndoCmdCount() == 1);
        CHECK(p1->getChildCount() == 0);
        CHECK(p2->getChildCount() == 0);
        CHECK(p3->getChildCount() == 3);
        CHECK(p3->getChild(0).get() == y.get());
        CHECK(p3->getChild(1).get() == a.get());
        CHECK(p3->getChild(2).get() == b.get());

        mgr->undoOnce();
        CHECK(p1->getChildCount() == 1);
        CHECK(p1->getChild(0).get() == a.get());
        CHECK(p2->getChildCount() == 1);
        CHECK(p2->getChild(0).get() == b.get());
        CHECK(p3->getChildCount() == 1);
        CHECK(p3->getChild(0).get() == y.get());
        CHECK(a->getModel() == model.get());
        CHECK(b->getModel() == model.get());
        mgr->clearHistory();
    }

    // ---- 父子同时选中移动: 变为新父下兄弟, 一次 undo 还原嵌套 ----
    {
        mgr->clearHistory();
        EModelPtr model(new EModel());
        ENodePtr root = model->getRoot();
        ENodePtr gp(new ENode());
        gp->setName("GP");
        ENodePtr x(new ENode());
        x->setName("X");
        CHECK(root->addChild(gp));
        CHECK(root->addChild(x));
        ENodePtr p(new ENode());
        p->setName("P");
        CHECK(gp->addChild(p));
        ENodePtr c(new ENode());
        c->setName("C");
        ENodePtr d(new ENode());
        d->setName("D");
        CHECK(p->addChild(c));
        CHECK(p->addChild(d));

        model->OnSelectionChanged({ p, c });
        model->OnChangeParentOfSelectin(x);
        CHECK(mgr->getUndoCmdCount() == 1);
        CHECK(gp->getChildCount() == 0);
        CHECK(x->getChildCount() == 2);
        CHECK(x->getChild(0).get() == p.get());
        CHECK(x->getChild(1).get() == c.get());
        CHECK(p->getChildCount() == 1);
        CHECK(p->getChild(0).get() == d.get());
        CHECK(p->getModel() == model.get());
        CHECK(c->getModel() == model.get());
        CHECK(d->getModel() == model.get());

        mgr->undoOnce();
        CHECK(gp->getChildCount() == 1);
        CHECK(gp->getChild(0).get() == p.get());
        CHECK(x->getChildCount() == 0);
        CHECK(p->getChildCount() == 2);
        CHECK(p->getChild(0).get() == c.get());
        CHECK(p->getChild(1).get() == d.get());
        CHECK(p->getModel() == model.get());
        CHECK(c->getModel() == model.get());
        CHECK(d->getModel() == model.get());
        mgr->clearHistory();
    }

    // ---- 守卫: 自身/成环/已在目标父下/根节点/空选择不产生命令 ----
    {
        mgr->clearHistory();
        EModelPtr model(new EModel());
        ENodePtr root = model->getRoot();
        ENodePtr p(new ENode());
        p->setName("P");
        ENodePtr c(new ENode());
        c->setName("C");
        ENodePtr x(new ENode());
        x->setName("X");
        CHECK(root->addChild(p));
        CHECK(root->addChild(x));
        CHECK(p->addChild(c));

        // 目标为自身
        model->OnSelectionChanged({ p });
        model->OnChangeParentOfSelectin(p);
        CHECK(mgr->getUndoCmdCount() == 0);
        CHECK(p->getParent(0) == root.get());

        // 节点已在目标父下
        model->OnSelectionChanged({ c });
        model->OnChangeParentOfSelectin(p);
        CHECK(mgr->getUndoCmdCount() == 0);
        CHECK(c->getParent(0) == p.get());

        // 目标为被拖节点的后代(成环)
        model->OnSelectionChanged({ p });
        model->OnChangeParentOfSelectin(c);
        CHECK(mgr->getUndoCmdCount() == 0);
        CHECK(p->getParent(0) == root.get());

        // 根节点选中
        model->OnSelectionChanged({ root });
        model->OnChangeParentOfSelectin(x);
        CHECK(mgr->getUndoCmdCount() == 0);
        CHECK(root->getParentCount() == 0);

        // 空选择
        model->OnSelectionChanged({});
        model->OnChangeParentOfSelectin(x);
        CHECK(mgr->getUndoCmdCount() == 0);
        mgr->clearHistory();

        // 抑制期间只移动不记录
        model->OnSelectionChanged({ p });
        {
            ECmdSuppressScope suppress;
            model->OnChangeParentOfSelectin(x);
        }
        CHECK(x->getChildCount() == 1);
        CHECK(x->getChild(0).get() == p.get());
        CHECK(p->getChildCount() == 1);
        CHECK(c->getModel() == model.get());
        CHECK(mgr->getUndoCmdCount() == 0);
        mgr->clearHistory();
    }
}

// EModel::OnCopyNode: 单/多选浅复制并插入源节点下方, 属性复制, 根节点跳过。
void testEModelCopyNode()
{
    ECmdManager* mgr = ECmdManager::instance();
    mgr->clearHistory();

    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr a(new ENode());
    a->setName("A");
    ENodePtr b(new ENode());
    b->setName("B");
    ENodePtr c(new ENode());
    c->setName("C");
    CHECK(root->addChild(a));
    CHECK(root->addChild(b));
    CHECK(root->addChild(c));
    ENodePtr a1(new ENode());
    a1->setName("A1");
    CHECK(a->addChild(a1));

    // 空选择: 无变化
    model->OnCopyNode();
    CHECK(root->getChildCount() == 3);

    // 单选 A: 副本紧跟 A 下方(同为 root 子节点), 浅复制不带子节点, 保留新 id
    model->OnSelectionChanged({ a });
    model->OnCopyNode();
    CHECK(root->getChildCount() == 4);
    ENodePtr copyA = root->getChild(1);
    CHECK(copyA != nullptr);
    if (copyA != nullptr)
    {
        CHECK(copyA.get() != a.get());
        CHECK(copyA->getName() == "A");
        CHECK(copyA->getId() != a->getId());
        CHECK(copyA->getParentCount() == 1);
        CHECK(copyA->getParent(0) == root.get());
        CHECK(copyA->getModel() == model.get());
        CHECK(copyA->getChildCount() == 0); // 浅复制: 不带子节点
    }
    CHECK(a->getChildCount() == 1);         // 源子树不变
    CHECK(root->getChild(0).get() == a.get());
    CHECK(root->getChild(2).get() == b.get());
    CHECK(root->getChild(3).get() == c.get());

    // 复制命令: 单条描述 + undo 移除副本(副本脱离模型) + redo 恢复原位/model
    CHECK(mgr->getUndoCmdCount() == 1);
    {
        std::stack<ECmdPtr> undoStack = mgr->getUndoCmdStack();
        CHECK(!undoStack.empty());
        if (!undoStack.empty())
        {
            CHECK(undoStack.top()->getDescription() == "Copy Node A");
        }
    }
    mgr->undoOnce();
    CHECK(root->getChildCount() == 3);
    CHECK(root->getChild(0).get() == a.get());
    CHECK(root->getChild(2).get() == c.get());
    CHECK(copyA->getParentCount() == 0);
    CHECK(copyA->getModel() == nullptr);
    CHECK(copyA->getChildCount() == 0);
    mgr->redoOnce();
    CHECK(root->getChildCount() == 4);
    CHECK(root->getChild(1).get() == copyA.get());
    CHECK(root->getChild(2).get() == b.get());
    CHECK(copyA->getModel() == model.get());
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 0);

    // 多选(选择顺序逆序 C, A): 副本各自紧跟被选节点下方
    // 当前 root [A, copyA, B, C]
    model->OnSelectionChanged({ c, a });
    model->OnCopyNode();
    CHECK(root->getChildCount() == 6);
    // 预期 [A, copyA2, copyA, B, C, copyC]
    CHECK(root->getChild(0).get() == a.get());
    ENodePtr copyA2 = root->getChild(1);
    CHECK(copyA2 != nullptr);
    if (copyA2 != nullptr)
    {
        CHECK(copyA2.get() != a.get());
        CHECK(copyA2.get() != copyA.get());
        CHECK(copyA2->getName() == "A");
        CHECK(copyA2->getParent(0) == root.get());
    }
    CHECK(root->getChild(2).get() == copyA.get());
    CHECK(root->getChild(3).get() == b.get());
    CHECK(root->getChild(4).get() == c.get());
    ENodePtr copyC = root->getChild(5);
    CHECK(copyC != nullptr);
    if (copyC != nullptr)
    {
        CHECK(copyC.get() != c.get());
        CHECK(copyC->getName() == "C");
        CHECK(copyC->getParent(0) == root.get());
        CHECK(copyC->getModel() == model.get());
    }

    // 多选复制合并为一条命令, 一次 undo/redo 处理全部副本
    CHECK(mgr->getUndoCmdCount() == 2);
    {
        std::stack<ECmdPtr> undoStack = mgr->getUndoCmdStack();
        CHECK(!undoStack.empty());
        if (!undoStack.empty())
        {
            CHECK(undoStack.top()->getDescription() == "Copy 2 Nodes");
        }
    }
    mgr->undoOnce();
    CHECK(root->getChildCount() == 4);
    CHECK(root->getChild(0).get() == a.get());
    CHECK(root->getChild(1).get() == copyA.get());
    CHECK(root->getChild(2).get() == b.get());
    CHECK(root->getChild(3).get() == c.get());
    CHECK(copyA2->getParentCount() == 0);
    CHECK(copyC->getParentCount() == 0);
    CHECK(copyA2->getModel() == nullptr);
    CHECK(copyC->getModel() == nullptr);
    mgr->redoOnce();
    CHECK(root->getChildCount() == 6);
    CHECK(root->getChild(1).get() == copyA2.get());
    CHECK(root->getChild(2).get() == copyA.get());
    CHECK(root->getChild(5).get() == copyC.get());
    CHECK(copyA2->getModel() == model.get());
    CHECK(copyC->getModel() == model.get());

    // 根节点选中: 无父节点, 跳过不复制(不产生新命令)
    model->OnSelectionChanged({ root });
    model->OnCopyNode();
    CHECK(root->getChildCount() == 6);
    CHECK(mgr->getUndoCmdCount() == 2);

    // 父子同时选中复制: 各自复制并插到各自父节点中源节点下方
    {
        mgr->clearHistory();
        EModelPtr model2(new EModel());
        ENodePtr r = model2->getRoot();
        ENodePtr p(new ENode());
        p->setName("P");
        CHECK(r->addChild(p));
        ENodePtr c1(new ENode());
        c1->setName("C1");
        ENodePtr c2(new ENode());
        c2->setName("C2");
        CHECK(p->addChild(c1));
        CHECK(p->addChild(c2));

        model2->OnSelectionChanged({ p, c1 });
        model2->OnCopyNode();
        CHECK(r->getChildCount() == 2); // [P, copyP]
        CHECK(r->getChild(0).get() == p.get());
        ENodePtr copyP = r->getChild(1);
        CHECK(copyP != nullptr);
        if (copyP != nullptr)
        {
            CHECK(copyP.get() != p.get());
            CHECK(copyP->getName() == "P");
            CHECK(copyP->getChildCount() == 0); // 浅复制
        }
        CHECK(p->getChildCount() == 3); // [C1, copyC1, C2]
        CHECK(p->getChild(0).get() == c1.get());
        ENodePtr copyC1 = p->getChild(1);
        CHECK(copyC1 != nullptr);
        if (copyC1 != nullptr)
        {
            CHECK(copyC1.get() != c1.get());
            CHECK(copyC1->getName() == "C1");
            CHECK(copyC1->getParent(0) == p.get());
            CHECK(copyC1->getModel() == model2.get());
        }
        CHECK(p->getChild(2).get() == c2.get());

        // 一次 undo 移除两个副本, redo 恢复嵌套与 model 绑定
        CHECK(mgr->getUndoCmdCount() == 1);
        mgr->undoOnce();
        CHECK(r->getChildCount() == 1);
        CHECK(r->getChild(0).get() == p.get());
        CHECK(p->getChildCount() == 2);
        CHECK(p->getChild(0).get() == c1.get());
        CHECK(p->getChild(1).get() == c2.get());
        CHECK(copyP->getParentCount() == 0);
        CHECK(copyC1->getParentCount() == 0);
        CHECK(copyP->getModel() == nullptr);
        CHECK(copyC1->getModel() == nullptr);
        mgr->redoOnce();
        CHECK(r->getChildCount() == 2);
        CHECK(r->getChild(1).get() == copyP.get());
        CHECK(p->getChildCount() == 3);
        CHECK(p->getChild(1).get() == copyC1.get());
        CHECK(copyP->getModel() == model2.get());
        CHECK(copyC1->getModel() == model2.get());
        mgr->clearHistory();
    }

    // 属性复制(反射属性 int/EString/Variant, 以 ENodeDemo 为例)
    {
        mgr->clearHistory();
        EManager* manager = EManager::instance();
        ENodePtr demo = manager->newNode("ENodeDemo");
        CHECK(demo != nullptr);
        if (demo != nullptr)
        {
            EModelPtr model3(new EModel());
            ENodePtr r = model3->getRoot();
            demo->setName("DemoSrc");
            ENodeMetaPtr demoMeta = demo->getOrCreatMeta();
            ENodeMetaPropertyPtr intProp = demoMeta->getProperty("ui_testInt");
            CHECK(intProp != nullptr);
            if (intProp != nullptr)
            {
                intProp->setPropertyValue(EVariant(77));
            }
            ENodeMetaPropertyPtr strProp = demoMeta->getProperty("ui_testString");
            CHECK(strProp != nullptr);
            if (strProp != nullptr)
            {
                strProp->setPropertyValue(EVariant(EString("hello_copy")));
            }
            ENodeMetaPropertyPtr varProp = demoMeta->getProperty("ui_testVariant");
            CHECK(varProp != nullptr);
            if (varProp != nullptr)
            {
                varProp->setPropertyValue(EVariant(EString("variant_copy")));
            }
            CHECK(r->addChild(demo)); // addChild 绑定 model
            ENodePtr demoChild(new ENode());
            CHECK(demo->addChild(demoChild));

            model3->OnSelectionChanged({ demo });
            model3->OnCopyNode();
            CHECK(r->getChildCount() == 2);
            ENodePtr demoCopy = r->getChild(1);
            CHECK(demoCopy != nullptr);
            if (demoCopy != nullptr)
            {
                ENodeMetaPtr copyMeta = demoCopy->getOrCreatMeta();
                CHECK(copyMeta->getClassName() == "ENodeDemo");
                CHECK(demoCopy.get() != demo.get());
                CHECK(demoCopy->getName() == "DemoSrc");
                CHECK(demoCopy->getId() != demo->getId());
                CHECK(demoCopy->getChildCount() == 0); // 浅复制不带子节点
                CHECK(demoCopy->getModel() == model3.get());
                EVariant got;
                ENodeMetaPropertyPtr copyInt = copyMeta->getProperty("ui_testInt");
                CHECK(copyInt != nullptr);
                if (copyInt != nullptr)
                {
                    copyInt->getPropertyValue(got);
                    CHECK(got.m_type == EVariant::INT);
                    CHECK(got.to_int() == 77);
                }
                ENodeMetaPropertyPtr copyStr = copyMeta->getProperty("ui_testString");
                CHECK(copyStr != nullptr);
                if (copyStr != nullptr)
                {
                    copyStr->getPropertyValue(got);
                    CHECK(got.m_type == EVariant::STRING);
                    CHECK(got.to_EString() == "hello_copy");
                }
                ENodeMetaPropertyPtr copyVar = copyMeta->getProperty("ui_testVariant");
                CHECK(copyVar != nullptr);
                if (copyVar != nullptr)
                {
                    copyVar->getPropertyValue(got);
                    CHECK(got.m_type == EVariant::STRING);
                    CHECK(got.to_EString() == "variant_copy");
                }
            }

            // 复制命令 undo/redo: 副本属性保留, model 绑定随插入/移除切换
            CHECK(mgr->getUndoCmdCount() == 1);
            mgr->undoOnce();
            CHECK(r->getChildCount() == 1);
            CHECK(demoCopy != nullptr);
            if (demoCopy != nullptr)
            {
                CHECK(demoCopy->getParentCount() == 0);
                CHECK(demoCopy->getModel() == nullptr);
            }
            mgr->redoOnce();
            CHECK(r->getChildCount() == 2);
            CHECK(r->getChild(1).get() == demoCopy.get());
            if (demoCopy != nullptr)
            {
                CHECK(demoCopy->getModel() == model3.get());
            }
            mgr->clearHistory();
        }
    }

    // 抑制期间复制不记录命令
    {
        mgr->clearHistory();
        EModelPtr model4(new EModel());
        ENodePtr r = model4->getRoot();
        ENodePtr src(new ENode());
        src->setName("SuppressedCopySrc");
        CHECK(r->addChild(src));
        model4->OnSelectionChanged({ src });
        {
            ECmdSuppressScope suppress;
            model4->OnCopyNode();
        }
        CHECK(r->getChildCount() == 2);
        CHECK(mgr->getUndoCmdCount() == 0);
        mgr->clearHistory();
    }

    mgr->clearHistory();
}

// EModel::OnCopyWithSubNodes: 深复制选中节点及其子树, 插入源节点下方, undo/redo 整树移除/恢复。
void testEModelCopyWithSubNodes()
{
    ECmdManager* mgr = ECmdManager::instance();
    mgr->clearHistory();

    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    ENodePtr p(new ENode());
    p->setName("P");
    ENodePtr x(new ENode());
    x->setName("X");
    CHECK(root->addChild(p));
    CHECK(root->addChild(x));
    ENodePtr c1(new ENode());
    c1->setName("C1");
    ENodePtr c2(new ENode());
    c2->setName("C2");
    CHECK(p->addChild(c1));
    CHECK(p->addChild(c2));
    ENodePtr g(new ENode());
    g->setName("G");
    CHECK(c1->addChild(g));

    // 空选择: 无变化
    model->OnCopyWithSubNodes();
    CHECK(root->getChildCount() == 2);

    // 单选 P: 深复制整棵子树, 插到 P 正下方
    model->OnSelectionChanged({ p });
    model->OnCopyWithSubNodes();
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(root->getChildCount() == 3);
    ENodePtr copyP = root->getChild(1);
    CHECK(copyP != nullptr);
    if (copyP != nullptr)
    {
        CHECK(copyP.get() != p.get());
        CHECK(copyP->getName() == "P");
        CHECK(copyP->getId() != p->getId());
        CHECK(copyP->getParent(0) == root.get());
        CHECK(copyP->getModel() == model.get());
        CHECK(copyP->getChildCount() == 2);
        ENodePtr copyC1 = copyP->getChild(0);
        ENodePtr copyC2 = copyP->getChild(1);
        CHECK(copyC1 != nullptr);
        CHECK(copyC2 != nullptr);
        if (copyC1 != nullptr)
        {
            CHECK(copyC1.get() != c1.get());
            CHECK(copyC1->getName() == "C1");
            CHECK(copyC1->getId() != c1->getId());
            CHECK(copyC1->getModel() == model.get());
            CHECK(copyC1->getChildCount() == 1);
            if (copyC1->getChildCount() == 1)
            {
                ENodePtr copyG = copyC1->getChild(0);
                CHECK(copyG.get() != g.get());
                CHECK(copyG->getName() == "G");
                CHECK(copyG->getModel() == model.get());
            }
        }
        if (copyC2 != nullptr)
        {
            CHECK(copyC2.get() != c2.get());
            CHECK(copyC2->getName() == "C2");
            CHECK(copyC2->getChildCount() == 0);
            CHECK(copyC2->getModel() == model.get());
        }
    }
    CHECK(root->getChild(2).get() == x.get());
    {
        std::stack<ECmdPtr> undoStack = mgr->getUndoCmdStack();
        CHECK(!undoStack.empty());
        if (!undoStack.empty())
        {
            CHECK(undoStack.top()->getDescription() == "Copy Sub Tree P");
        }
    }

    // undo 移除整棵副本子树并递归清 model; redo 整棵恢复
    mgr->undoOnce();
    CHECK(root->getChildCount() == 2);
    CHECK(root->getChild(0).get() == p.get());
    CHECK(root->getChild(1).get() == x.get());
    if (copyP != nullptr)
    {
        CHECK(copyP->getParentCount() == 0);
        CHECK(copyP->getModel() == nullptr);
        CHECK(copyP->getChildCount() == 2);
        if (copyP->getChildCount() == 2)
        {
            CHECK(copyP->getChild(0)->getModel() == nullptr);
            CHECK(copyP->getChild(1)->getModel() == nullptr);
            CHECK(copyP->getChild(0)->getChild(0)->getModel() == nullptr);
        }
    }
    mgr->redoOnce();
    CHECK(root->getChildCount() == 3);
    CHECK(root->getChild(1).get() == copyP.get());
    if (copyP != nullptr)
    {
        CHECK(copyP->getModel() == model.get());
        if (copyP->getChildCount() == 2)
        {
            CHECK(copyP->getChild(0)->getChild(0)->getModel() == model.get());
        }
    }
    mgr->clearHistory();

    // 多选兄弟(各带子树): 一次命令, 副本分别插在各自下方
    {
        mgr->clearHistory();
        EModelPtr m2(new EModel());
        ENodePtr r = m2->getRoot();
        ENodePtr p1(new ENode());
        p1->setName("P1");
        ENodePtr p2(new ENode());
        p2->setName("P2");
        CHECK(r->addChild(p1));
        CHECK(r->addChild(p2));
        ENodePtr a1(new ENode());
        a1->setName("A1");
        ENodePtr b1(new ENode());
        b1->setName("B1");
        CHECK(p1->addChild(a1));
        CHECK(p2->addChild(b1));

        m2->OnSelectionChanged({ p1, p2 });
        m2->OnCopyWithSubNodes();
        CHECK(mgr->getUndoCmdCount() == 1);
        CHECK(r->getChildCount() == 4); // [P1, P1', P2, P2']
        CHECK(r->getChild(0).get() == p1.get());
        ENodePtr cp1 = r->getChild(1);
        CHECK(cp1 != nullptr);
        if (cp1 != nullptr)
        {
            CHECK(cp1->getName() == "P1");
            CHECK(cp1->getChildCount() == 1);
            if (cp1->getChildCount() == 1)
            {
                CHECK(cp1->getChild(0)->getName() == "A1");
                CHECK(cp1->getChild(0).get() != a1.get());
            }
        }
        CHECK(r->getChild(2).get() == p2.get());
        ENodePtr cp2 = r->getChild(3);
        CHECK(cp2 != nullptr);
        if (cp2 != nullptr)
        {
            CHECK(cp2->getName() == "P2");
            CHECK(cp2->getChildCount() == 1);
            if (cp2->getChildCount() == 1)
            {
                CHECK(cp2->getChild(0)->getName() == "B1");
                CHECK(cp2->getChild(0).get() != b1.get());
            }
        }
        {
            std::stack<ECmdPtr> undoStack = mgr->getUndoCmdStack();
            CHECK(!undoStack.empty());
            if (!undoStack.empty())
            {
                CHECK(undoStack.top()->getDescription() == "Copy 2 Sub Trees");
            }
        }
        mgr->undoOnce();
        CHECK(r->getChildCount() == 2);
        CHECK(r->getChild(0).get() == p1.get());
        CHECK(r->getChild(1).get() == p2.get());
        CHECK(cp1 != nullptr && cp1->getParentCount() == 0);
        CHECK(cp2 != nullptr && cp2->getParentCount() == 0);
        mgr->clearHistory();
    }

    // 父子同时选中: 只复制顶层父节点整棵子树(子节点不单独再复制)
    {
        mgr->clearHistory();
        EModelPtr m3(new EModel());
        ENodePtr r = m3->getRoot();
        ENodePtr p(new ENode());
        p->setName("P");
        CHECK(r->addChild(p));
        ENodePtr c(new ENode());
        c->setName("C");
        CHECK(p->addChild(c));

        m3->OnSelectionChanged({ p, c });
        m3->OnCopyWithSubNodes();
        CHECK(mgr->getUndoCmdCount() == 1);
        CHECK(r->getChildCount() == 2); // [P, copyP], C 不单独复制到 R 下
        ENodePtr cp = r->getChild(1);
        CHECK(cp != nullptr);
        if (cp != nullptr)
        {
            CHECK(cp->getName() == "P");
            CHECK(cp->getChildCount() == 1);
            if (cp->getChildCount() == 1)
            {
                CHECK(cp->getChild(0)->getName() == "C");
                CHECK(cp->getChild(0).get() != c.get());
            }
        }
        mgr->undoOnce();
        CHECK(r->getChildCount() == 1);
        CHECK(p->getChildCount() == 1);
        mgr->clearHistory();
    }

    // 根节点选中跳过 / 抑制期间不记录命令
    {
        mgr->clearHistory();
        EModelPtr m4(new EModel());
        ENodePtr r = m4->getRoot();
        ENodePtr n(new ENode());
        n->setName("N");
        CHECK(r->addChild(n));

        m4->OnSelectionChanged({ r });
        m4->OnCopyWithSubNodes();
        CHECK(r->getChildCount() == 1);
        CHECK(mgr->getUndoCmdCount() == 0);

        m4->OnSelectionChanged({ n });
        {
            ECmdSuppressScope suppress;
            m4->OnCopyWithSubNodes();
        }
        CHECK(r->getChildCount() == 2);
        CHECK(mgr->getUndoCmdCount() == 0);
        mgr->clearHistory();
    }
}

// addChild/insertChild 只做 model 绑定, 不产生撤销命令; 拖拽换父同样不产生 Add 命令。
void testEModelAddChildDoesNotRecordCmd()
{
    ECmdManager* mgr = ECmdManager::instance();
    mgr->clearHistory();

    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();

    // addChild: 绑定 model(递归), 不生成命令
    ENodePtr childA(new ENode());
    childA->setName("ChildA");
    CHECK(root->addChild(childA));
    CHECK(childA->getModel() == model.get());
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 0);

    ENodePtr parent(new ENode());
    parent->setName("Parent");
    ENodePtr grandChild(new ENode());
    grandChild->setName("GrandChild");
    CHECK(parent->addChild(grandChild)); // parent 无 model
    CHECK(parent->getModel() == nullptr);
    CHECK(root->addChild(parent));
    CHECK(parent->getModel() == model.get());
    CHECK(grandChild->getModel() == model.get());
    CHECK(mgr->getUndoCmdCount() == 0);

    // 拖拽换父(OnChangeParentOfSelectin): 产生的是 Move 命令, 不是 Add 命令
    ENodePtr target(new ENode());
    target->setName("Target");
    CHECK(root->addChild(target));
    model->OnSelectionChanged({ childA });
    model->OnChangeParentOfSelectin(target);
    CHECK(childA->getParentCount() == 1);
    CHECK(childA->getParent(0) == target.get());
    CHECK(target->getChildCount() == 1);
    CHECK(target->getChild(0).get() == childA.get());
    CHECK(childA->getModel() == model.get());
    CHECK(mgr->getUndoCmdCount() == 1);
    {
        std::stack<ECmdPtr> undoStack = mgr->getUndoCmdStack();
        CHECK(!undoStack.empty());
        if (!undoStack.empty())
        {
            CHECK(undoStack.top()->getDescription() == "Move Node ChildA");
        }
    }

    mgr->clearHistory();
}

// 命令记录抑制: 嵌套作用域内 pushECmd 被忽略且不影响已有 redo 栈; 退出后恢复正常。
void testSuppressCommandRecording()
{
    ECmdManager* mgr = ECmdManager::instance();
    mgr->clearHistory();
    CHECK(!mgr->isSuppressed());

    CommandRecorder rec;
    ECmdPtr cmdA = makeCommand(rec, "A");
    mgr->pushECmd(cmdA);
    CHECK(mgr->getUndoCmdCount() == 1);
    mgr->undoOnce(); // undo A → undo=0, redo=1
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 1);

    ECmdPtr cmdB = makeCommand(rec, "B");
    ECmdPtr cmdC = makeCommand(rec, "C");
    // 嵌套抑制期间直接 pushECmd 被忽略, redo 栈保持
    {
        ECmdSuppressScope outer;
        CHECK(mgr->isSuppressed());
        mgr->pushECmd(cmdB);
        CHECK(mgr->getUndoCmdCount() == 0);
        CHECK(mgr->getRedoCmdCount() == 1);

        {
            ECmdSuppressScope inner;
            CHECK(mgr->isSuppressed());
            mgr->pushECmd(cmdC);
            CHECK(mgr->getUndoCmdCount() == 0);
            CHECK(mgr->getRedoCmdCount() == 1);
        }
        CHECK(mgr->isSuppressed()); // 内层结束外层仍生效
        mgr->pushECmd(cmdB);
        CHECK(mgr->getUndoCmdCount() == 0);
        CHECK(mgr->getRedoCmdCount() == 1);
    }
    CHECK(!mgr->isSuppressed());

    // 抑制期间 addChild 仍正常绑定 model(初始化建树场景)
    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    {
        ECmdSuppressScope scope;
        ENodePtr child(new ENode());
        CHECK(root->addChild(child));
        CHECK(child->getModel() == model.get());
    }

    // 退出抑制后: redo 栈仍可重做, 新命令正常入栈
    mgr->redoOnce();
    CHECK(logEquals(rec.redoLog, {"A"}));
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 0);

    ECmdPtr cmdD = makeCommand(rec, "D");
    mgr->pushECmd(cmdD);
    CHECK(mgr->getUndoCmdCount() == 2);
    CHECK(mgr->getRedoCmdCount() == 0);

    // cmdB/cmdC 被抑制丢弃, 未进入任何栈
    mgr->undoOnce(); // D
    mgr->undoOnce(); // A
    CHECK(logEquals(rec.undoLog, {"A", "D", "A"}));
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 2);

    mgr->clearHistory();
}

} // namespace

void testECmdManager()
{
    testECmdBasics();
    testManagerEmptyStacks();
    testSingleCommandUndoRedo();
    testUndoRedoOrder();
    testInterleavedUndoRedo();
    testPushAfterUndoClearsRedo();
    testPushNullCommand();
    testMixedCommandTypes();
    testSameCommandPushedTwice();
    testClearHistory();
    testECmdAddNode();
    testECmdDeleteNode();
    testECmdDeleteWithSubNodes();
    testECmdMoveNode();
    testECmdCopyNode();
    testECmdCopyWithSubNodes();
    testEModelDeleteRecordsSingleCmd();
    testEModelMoveRecordsSingleCmd();
    testEModelCopyNode();
    testEModelCopyWithSubNodes();
    testEModelAddChildDoesNotRecordCmd();
    testSuppressCommandRecording();
}
