#include "test_ecmd_manager.h"
#include "test_check.h"

#include <initializer_list>
#include <string>
#include <type_traits>
#include <vector>

#include <Command/ECmd.h>
#include <Command/ECmdManager.h>
#include <Command/ECmdAddNode.h>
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
    mgr->processUndoOnce();
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 0);

    mgr->processRedoOnce();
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

    mgr->processUndoOnce();
    CHECK(logEquals(rec.undoLog, {"A"}));
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 1);
    CHECK(rawA->getRefCount() == 2);

    mgr->processRedoOnce();
    CHECK(logEquals(rec.redoLog, {"A"}));
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 0);
    CHECK(rawA->getRefCount() == 2);

    // 反复 undo/redo 交替: 每次均调用对应虚函数。
    mgr->processUndoOnce();
    mgr->processRedoOnce();
    CHECK(logEquals(rec.undoLog, {"A", "A"}));
    CHECK(logEquals(rec.redoLog, {"A", "A"}));

    // 第 3 次 undo 后撤销栈为空: 多余的 undo 为空操作, 不重复调用 undo()。
    mgr->processUndoOnce();
    mgr->processUndoOnce();
    CHECK(logEquals(rec.undoLog, {"A", "A", "A"}));
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 1);

    // 第 3 次 redo 后重做栈为空: 多余的 redo 为空操作。
    mgr->processRedoOnce();
    mgr->processRedoOnce();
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
    mgr->processUndoOnce();
    CHECK(logEquals(rec.undoLog, {"C"}));
    mgr->processUndoOnce();
    CHECK(logEquals(rec.undoLog, {"C", "B"}));
    mgr->processUndoOnce();
    CHECK(logEquals(rec.undoLog, {"C", "B", "A"}));
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 3);

    // 连续 redo: A → B → C(恢复原执行顺序)。
    mgr->processRedoOnce();
    CHECK(logEquals(rec.redoLog, {"A"}));
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 2);
    mgr->processRedoOnce();
    CHECK(logEquals(rec.redoLog, {"A", "B"}));
    mgr->processRedoOnce();
    CHECK(logEquals(rec.redoLog, {"A", "B", "C"}));
    CHECK(mgr->getUndoCmdCount() == 3);
    CHECK(mgr->getRedoCmdCount() == 0);

    // 再次全量撤销 → 全量重做: 顺序仍一致(验证 redo 栈的压入顺序)。
    mgr->processUndoOnce();
    mgr->processUndoOnce();
    mgr->processUndoOnce();
    CHECK(logEquals(rec.undoLog, {"C", "B", "A", "C", "B", "A"}));
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 3);

    mgr->processRedoOnce();
    mgr->processRedoOnce();
    mgr->processRedoOnce();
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

    mgr->processUndoOnce();   // undo C → (2,1)
    CHECK(logEquals(rec.undoLog, {"C"}));
    CHECK(mgr->getUndoCmdCount() == 2);
    CHECK(mgr->getRedoCmdCount() == 1);

    mgr->processRedoOnce();   // redo C → (3,0)
    CHECK(logEquals(rec.redoLog, {"C"}));
    CHECK(mgr->getUndoCmdCount() == 3);
    CHECK(mgr->getRedoCmdCount() == 0);

    mgr->processUndoOnce();   // undo C → (2,1)
    mgr->processUndoOnce();   // undo B → (1,2)
    CHECK(logEquals(rec.undoLog, {"C", "C", "B"}));
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 2);

    mgr->processRedoOnce();   // redo B → (2,1)
    CHECK(logEquals(rec.redoLog, {"C", "B"}));
    CHECK(mgr->getUndoCmdCount() == 2);
    CHECK(mgr->getRedoCmdCount() == 1);

    mgr->processUndoOnce();   // undo B → (1,2)
    mgr->processUndoOnce();   // undo A → (0,3)
    CHECK(logEquals(rec.undoLog, {"C", "C", "B", "B", "A"}));
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 3);

    mgr->processRedoOnce();   // redo A → (1,2)
    mgr->processRedoOnce();   // redo B → (2,1)
    mgr->processRedoOnce();   // redo C → (3,0)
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

    mgr->processUndoOnce();   // undo C → undo=2, redo=1
    mgr->processUndoOnce();   // undo B → undo=1, redo=2
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 2);

    // 撤销后 push 新命令: redo 栈应被清空, B/C 不可再重做。
    mgr->pushECmd(cmdD);
    CHECK(mgr->getUndoCmdCount() == 2);
    CHECK(mgr->getRedoCmdCount() == 0);

    mgr->processRedoOnce();
    CHECK(rec.redoLog.empty());
    CHECK(mgr->getUndoCmdCount() == 2);
    CHECK(mgr->getRedoCmdCount() == 0);

    // 后续 undo: D → A; 再 redo: A → D。
    mgr->processUndoOnce();
    mgr->processUndoOnce();
    CHECK(logEquals(rec.undoLog, {"C", "B", "D", "A"}));
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 2);

    mgr->processRedoOnce();
    mgr->processRedoOnce();
    CHECK(logEquals(rec.redoLog, {"A", "D"}));
    CHECK(mgr->getUndoCmdCount() == 2);
    CHECK(mgr->getRedoCmdCount() == 0);

    // B/C 已被丢弃在 redo 栈之外, 之后不会再被调用。
    mgr->processUndoOnce();
    mgr->processUndoOnce();
    mgr->processUndoOnce();
    mgr->processRedoOnce();
    mgr->processRedoOnce();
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
    mgr->processUndoOnce();
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 1);

    mgr->pushECmd(ECmdPtr());
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 1);

    // redo 栈内容仍可正常重做。
    mgr->processRedoOnce();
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

    mgr->processUndoOnce(); // custom
    CHECK(logEquals(rec.undoLog, {"Custom"}));
    mgr->processUndoOnce(); // A
    CHECK(logEquals(rec.undoLog, {"Custom", "A"}));

    mgr->processRedoOnce(); // A
    CHECK(logEquals(rec.redoLog, {"A"}));
    mgr->processRedoOnce(); // custom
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

    mgr->processUndoOnce();
    CHECK(logEquals(rec.undoLog, {"A"}));
    CHECK(rawA->getRefCount() == 3); // 局部 + undo 栈 1 + redo 栈 1
    mgr->processUndoOnce();
    CHECK(logEquals(rec.undoLog, {"A", "A"}));
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 2);
    CHECK(rawA->getRefCount() == 3);

    mgr->processRedoOnce();
    mgr->processRedoOnce();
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
    mgr->processUndoOnce();
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 1);

    mgr->clearHistory();
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 0);
    // 栈中引用被释放, 只剩测试持有的局部引用。
    CHECK(cmdA->getRefCount() == 1);
    CHECK(cmdB->getRefCount() == 1);

    // 清空后 undo/redo 均为空操作。
    mgr->processUndoOnce();
    mgr->processRedoOnce();
    CHECK(logEquals(rec.undoLog, {"B"}));
    CHECK(rec.redoLog.empty());
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 0);

    // 清空后仍可正常使用。
    mgr->pushECmd(cmdA);
    mgr->processUndoOnce();
    mgr->processRedoOnce();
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

    mgr->clearHistory();
}

// EModel::OnAddChild 自动记录 ECmdAddNode: addChild 后入栈; undo 移除, redo 插回;
// 递归绑定后代不重复生成命令; redo 不再生成新命令。
void testEModelOnAddChildRecordsCmd()
{
    ECmdManager* mgr = ECmdManager::instance();
    mgr->clearHistory();

    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    CHECK(mgr->getUndoCmdCount() == 0);

    // 第一次 addChild: 生成 1 条 Add 命令
    ENodePtr childA(new ENode());
    childA->setName("AutoChildA");
    CHECK(root->addChild(childA));
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 0);
    CHECK(childA->getModel() == model.get());

    // 第二次 addChild: 再生成 1 条; undo 按 LIFO 先移除 B 再移除 A
    ENodePtr childB(new ENode());
    childB->setName("AutoChildB");
    CHECK(root->addChild(childB));
    CHECK(mgr->getUndoCmdCount() == 2);
    CHECK(root->getChildCount() == 2);

    mgr->processUndoOnce();
    CHECK(root->getChildCount() == 1);
    CHECK(root->getChild(0).get() == childA.get());
    CHECK(childB->getParentCount() == 0);
    CHECK(childB->getModel() == nullptr);

    mgr->processUndoOnce();
    CHECK(root->getChildCount() == 0);
    CHECK(childA->getParentCount() == 0);
    CHECK(childA->getModel() == nullptr);
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 2);

    // redo 按原顺序插回 A、B, 且不再产生新命令
    mgr->processRedoOnce();
    CHECK(root->getChildCount() == 1);
    CHECK(root->getChild(0).get() == childA.get());
    CHECK(childA->getModel() == model.get());
    CHECK(mgr->getUndoCmdCount() == 1);

    mgr->processRedoOnce();
    CHECK(root->getChildCount() == 2);
    CHECK(root->getChild(0).get() == childA.get());
    CHECK(root->getChild(1).get() == childB.get());
    CHECK(childB->getModel() == model.get());
    CHECK(mgr->getUndoCmdCount() == 2);
    CHECK(mgr->getRedoCmdCount() == 0);
    mgr->clearHistory();
    CHECK(root->removeChildrenAll()); // 清空根节点, 后续场景从空树开始
    CHECK(root->getChildCount() == 0);

    // 带后代添加: 仅为新增的顶层节点生成 1 条命令, 后代递归绑定 model 不单独记命令
    ENodePtr parent(new ENode());
    parent->setName("ParentWithChild");
    ENodePtr grandChild(new ENode());
    grandChild->setName("GrandChild");
    CHECK(parent->addChild(grandChild)); // parent 不在模型内: 不生成命令
    CHECK(mgr->getUndoCmdCount() == 0);

    CHECK(root->addChild(parent));
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(parent->getModel() == model.get());
    CHECK(grandChild->getModel() == model.get());

    mgr->processUndoOnce();
    CHECK(root->getChildCount() == 0);
    CHECK(parent->getParentCount() == 0);
    CHECK(parent->getModel() == nullptr);
    CHECK(grandChild->getModel() == nullptr); // 后代 model 绑定一并解除

    mgr->processRedoOnce();
    CHECK(root->getChildCount() == 1);
    CHECK(root->getChild(0).get() == parent.get());
    CHECK(parent->getModel() == model.get());
    CHECK(grandChild->getModel() == model.get());

    mgr->clearHistory();
}

// 命令记录抑制: 嵌套作用域内 addChild 不生成命令且不影响 redo 栈, 结束后恢复记录。
void testSuppressCommandRecording()
{
    ECmdManager* mgr = ECmdManager::instance();
    mgr->clearHistory();

    EModelPtr model(new EModel());
    ENodePtr root = model->getRoot();
    CHECK(!mgr->isSuppressed());

    // 抑制期间: addChild 仍绑定 model, 但不生成命令; 支持嵌套
    {
        ECmdSuppressScope outer;
        CHECK(mgr->isSuppressed());

        ENodePtr childA(new ENode());
        CHECK(root->addChild(childA));
        CHECK(childA->getModel() == model.get());
        CHECK(mgr->getUndoCmdCount() == 0);

        {
            ECmdSuppressScope inner;
            CHECK(mgr->isSuppressed());
            ENodePtr childB(new ENode());
            CHECK(root->addChild(childB));
            CHECK(childB->getModel() == model.get());
            CHECK(mgr->getUndoCmdCount() == 0);
        }
        CHECK(mgr->isSuppressed()); // 内层结束外层仍生效
        ENodePtr childC(new ENode());
        CHECK(root->addChild(childC));
        CHECK(mgr->getUndoCmdCount() == 0);
    }
    CHECK(!mgr->isSuppressed());
    CHECK(root->getChildCount() == 3);
    CHECK(mgr->getUndoCmdCount() == 0);

    // 抑制结束后恢复正常记录
    ENodePtr childD(new ENode());
    CHECK(root->addChild(childD));
    CHECK(mgr->getUndoCmdCount() == 1);
    mgr->processUndoOnce();
    CHECK(root->getChildCount() == 3);
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 1);

    // 抑制期间直接 pushECmd 被忽略, 不影响已有 redo 栈
    ENodePtr childE;
    {
        ECmdSuppressScope scope;
        childE = new ENode();
        CHECK(root->addChild(childE));
        CHECK(mgr->getUndoCmdCount() == 0);
        CHECK(mgr->getRedoCmdCount() == 1); // redo 栈未被清空

        CommandRecorder rec;
        ECmdPtr ignored = makeCommand(rec, "Suppressed");
        mgr->pushECmd(ignored);
        CHECK(mgr->getUndoCmdCount() == 0);
        CHECK(mgr->getRedoCmdCount() == 1);
    }

    // 抑制结束后 redo 仍可用: D 插回原下标 3(E 被挤到其后)
    mgr->processRedoOnce();
    CHECK(root->getChildCount() == 5);
    CHECK(root->getChild(3).get() == childD.get());
    CHECK(root->getChild(4).get() == childE.get());
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 0);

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
    testEModelOnAddChildRecordsCmd();
    testSuppressCommandRecording();
}
