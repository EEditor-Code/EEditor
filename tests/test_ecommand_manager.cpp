#include "test_ecommand_manager.h"
#include "test_check.h"

#include <initializer_list>
#include <string>
#include <vector>

#include <Command/ECommand.h>
#include <Command/ECommandManager.h>

namespace
{

// 记录 undo/redo 委托执行结果的监听器:
// 每个命令绑定各自独立的成员函数, 便于断言执行顺序与传参。
class CommandRecorder
{
public:
    std::vector<std::string> undoLog;
    std::vector<std::string> redoLog;
    EItem* lastUndoArg = nullptr;
    EItem* lastRedoArg = nullptr;

    void onUndoA(EItem* item) { undoLog.push_back("A"); lastUndoArg = item; }
    void onUndoB(EItem* item) { undoLog.push_back("B"); lastUndoArg = item; }
    void onUndoC(EItem* item) { undoLog.push_back("C"); lastUndoArg = item; }
    void onUndoD(EItem* item) { undoLog.push_back("D"); lastUndoArg = item; }
    void onRedoA(EItem* item) { redoLog.push_back("A"); lastRedoArg = item; }
    void onRedoB(EItem* item) { redoLog.push_back("B"); lastRedoArg = item; }
    void onRedoC(EItem* item) { redoLog.push_back("C"); lastRedoArg = item; }
    void onRedoD(EItem* item) { redoLog.push_back("D"); lastRedoArg = item; }

    // 同一命令注册多个委托时用于验证按注册顺序执行。
    void onUndoFirst(EItem* item) { undoLog.push_back("first"); lastUndoArg = item; }
    void onUndoSecond(EItem* item) { undoLog.push_back("second"); lastUndoArg = item; }
    void onRedoFirst(EItem* item) { redoLog.push_back("first"); lastRedoArg = item; }
    void onRedoSecond(EItem* item) { redoLog.push_back("second"); lastRedoArg = item; }
};

template <auto UndoFn, auto RedoFn>
ECommandPtr makeRecorderCommand(CommandRecorder& rec)
{
    ECommandPtr cmd(new ECommand());
    cmd->registUndoDelegate(EBind<UndoFn>(&rec));
    cmd->registRedoDelegate(EBind<RedoFn>(&rec));
    return cmd;
}

ECommandPtr makeCommandA(CommandRecorder& rec)
{
    return makeRecorderCommand<&CommandRecorder::onUndoA,
                               &CommandRecorder::onRedoA>(rec);
}

ECommandPtr makeCommandB(CommandRecorder& rec)
{
    return makeRecorderCommand<&CommandRecorder::onUndoB,
                               &CommandRecorder::onRedoB>(rec);
}

ECommandPtr makeCommandC(CommandRecorder& rec)
{
    return makeRecorderCommand<&CommandRecorder::onUndoC,
                               &CommandRecorder::onRedoC>(rec);
}

ECommandPtr makeCommandD(CommandRecorder& rec)
{
    return makeRecorderCommand<&CommandRecorder::onUndoD,
                               &CommandRecorder::onRedoD>(rec);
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

// ECommand 自身行为: 初始状态、状态切换、委托注册顺序与传参、序列化数据。
void testECommandBasics()
{
    CommandRecorder rec;
    ECommandPtr cmd(new ECommand());

    CHECK(cmd->getState() == ECommand::STATE::NORMAL);
    CHECK(cmd->getStrForDebug().find("state=0") != EString::npos);

    cmd->setState(ECommand::STATE::UNDO);
    CHECK(cmd->getState() == ECommand::STATE::UNDO);
    CHECK(cmd->getStrForDebug().find("state=1") != EString::npos);

    cmd->setState(ECommand::STATE::REDO);
    CHECK(cmd->getState() == ECommand::STATE::REDO);
    CHECK(cmd->getStrForDebug().find("state=2") != EString::npos);

    cmd->setState(ECommand::STATE::NORMAL);
    CHECK(cmd->getState() == ECommand::STATE::NORMAL);

    // 未注册任何委托时执行 undo/redo: 不产生副作用, 不抛异常。
    EItemPtr target(new EItem());
    cmd->executeUndo(target.get());
    cmd->executeRedo(target.get());
    CHECK(rec.undoLog.empty());
    CHECK(rec.redoLog.empty());

    // 同一命令注册多个委托: 按注册顺序依次执行, 且 item 参数原样传入。
    cmd->registUndoDelegate(EBind<&CommandRecorder::onUndoFirst>(&rec));
    cmd->registUndoDelegate(EBind<&CommandRecorder::onUndoSecond>(&rec));
    cmd->registRedoDelegate(EBind<&CommandRecorder::onRedoFirst>(&rec));
    cmd->registRedoDelegate(EBind<&CommandRecorder::onRedoSecond>(&rec));

    cmd->executeUndo(target.get());
    CHECK(logEquals(rec.undoLog, {"first", "second"}));
    CHECK(rec.lastUndoArg == target.get());

    cmd->executeRedo(target.get());
    CHECK(logEquals(rec.redoLog, {"first", "second"}));
    CHECK(rec.lastRedoArg == target.get());

    // 注册空委托(未绑定目标): 执行时被跳过, 不影响其他委托。
    // 跨 DLL 场景: 空委托以 nullptr 标识, 不会因各模块 null_stub 地址不同而误判为已绑定。
    CommandRecorder rec2;
    ECommandPtr cmd2(new ECommand());
    cmd2->registUndoDelegate(EDelegateUndoRedo());
    cmd2->registUndoDelegate(EBind<&CommandRecorder::onUndoA>(&rec2));
    cmd2->registRedoDelegate(EDelegateUndoRedo());
    cmd2->registRedoDelegate(EBind<&CommandRecorder::onRedoA>(&rec2));
    CHECK(!EDelegateUndoRedo().has_target());
    cmd2->executeUndo(target.get());
    cmd2->executeRedo(target.get());
    CHECK(logEquals(rec2.undoLog, {"A"}));
    CHECK(logEquals(rec2.redoLog, {"A"}));

    // reset() 后委托恢复为未绑定状态; 直接调用空委托仍抛 bad_delegate_call。
    EDelegateUndoRedo resetDelegate = EBind<&CommandRecorder::onUndoA>(&rec2);
    CHECK(resetDelegate.has_target());
    resetDelegate.reset();
    CHECK(!resetDelegate.has_target());
    bool threwBadCall = false;
    try
    {
        resetDelegate(target.get());
    }
    catch (const bad_delegate_call&)
    {
        threwBadCall = true;
    }
    CHECK(threwBadCall);

    // 序列化数据存取。
    CHECK(cmd->getSerializedData().empty());
    cmd->setSerializedData({1, 2, 3});
    CHECK(cmd->getSerializedData().size() == 3);
    CHECK(cmd->getSerializedData()[0] == 1);
    CHECK(cmd->getSerializedData()[2] == 3);
    cmd->setSerializedData({});
    CHECK(cmd->getSerializedData().empty());
}

// 空栈场景: 单例、初始计数, undo/redo 在空栈上均为空操作。
void testManagerEmptyStacks()
{
    ECommandManager* mgr = ECommandManager::instance();
    CHECK(mgr != nullptr);
    CHECK(ECommandManager::instance() == mgr);

    mgr->clearHistory();
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 0);

    // 初始/清空后: undo 与 redo 都是空操作。
    mgr->processECommandUndoOnce();
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 0);

    mgr->processECommandRedoOnce();
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 0);

    mgr->printInfor();
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 0);
}

// 单命令: 入栈 → undo → redo 反复切换, 计数/状态/委托/引用计数均正确;
// 空栈上的多余 undo/redo 为空操作。
void testSingleCommandUndoRedo()
{
    ECommandManager* mgr = ECommandManager::instance();
    mgr->clearHistory();

    CommandRecorder rec;
    ECommandPtr cmdA = makeCommandA(rec);
    ECommand* rawA = cmdA.get();

    mgr->pushECommand(cmdA);
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 0);
    CHECK(rawA->getState() == ECommand::STATE::NORMAL);
    // 进入 undo 栈后由命令栈和局部变量各持有一份引用。
    CHECK(rawA->getRefCount() == 2);

    mgr->processECommandUndoOnce();
    CHECK(logEquals(rec.undoLog, {"A"}));
    CHECK(rec.lastUndoArg == rawA);
    CHECK(rawA->getState() == ECommand::STATE::UNDO);
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 1);
    CHECK(rawA->getRefCount() == 2);

    mgr->processECommandRedoOnce();
    CHECK(logEquals(rec.redoLog, {"A"}));
    CHECK(rec.lastRedoArg == rawA);
    CHECK(rawA->getState() == ECommand::STATE::REDO);
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 0);
    CHECK(rawA->getRefCount() == 2);

    // 反复 undo/redo 交替: 每次均执行对应委托且状态正确切换。
    mgr->processECommandUndoOnce();
    mgr->processECommandRedoOnce();
    CHECK(logEquals(rec.undoLog, {"A", "A"}));
    CHECK(logEquals(rec.redoLog, {"A", "A"}));
    CHECK(rawA->getState() == ECommand::STATE::REDO);

    // 第 3 次 undo 后撤销栈为空: 多余的 undo 为空操作, 不重复执行委托。
    mgr->processECommandUndoOnce();
    mgr->processECommandUndoOnce();
    CHECK(logEquals(rec.undoLog, {"A", "A", "A"}));
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 1);

    // 第 3 次 redo 后重做栈为空: 多余的 redo 为空操作。
    mgr->processECommandRedoOnce();
    mgr->processECommandRedoOnce();
    CHECK(logEquals(rec.redoLog, {"A", "A", "A"}));
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 0);

    mgr->clearHistory();
    CHECK(rawA->getRefCount() == 1);
}

// 多命令栈: undo 按后进先出顺序执行, redo 按原执行顺序恢复。
void testUndoRedoOrder()
{
    ECommandManager* mgr = ECommandManager::instance();
    mgr->clearHistory();

    CommandRecorder rec;
    ECommandPtr cmdA = makeCommandA(rec);
    ECommandPtr cmdB = makeCommandB(rec);
    ECommandPtr cmdC = makeCommandC(rec);
    mgr->pushECommand(cmdA);
    mgr->pushECommand(cmdB);
    mgr->pushECommand(cmdC);
    CHECK(mgr->getUndoCmdCount() == 3);
    CHECK(mgr->getRedoCmdCount() == 0);

    // 连续 undo: C → B → A(后进先出)。
    mgr->processECommandUndoOnce();
    CHECK(logEquals(rec.undoLog, {"C"}));
    CHECK(cmdC->getState() == ECommand::STATE::UNDO);
    mgr->processECommandUndoOnce();
    CHECK(logEquals(rec.undoLog, {"C", "B"}));
    CHECK(cmdB->getState() == ECommand::STATE::UNDO);
    mgr->processECommandUndoOnce();
    CHECK(logEquals(rec.undoLog, {"C", "B", "A"}));
    CHECK(cmdA->getState() == ECommand::STATE::UNDO);
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 3);

    // 连续 redo: A → B → C(恢复原执行顺序)。
    mgr->processECommandRedoOnce();
    CHECK(logEquals(rec.redoLog, {"A"}));
    CHECK(cmdA->getState() == ECommand::STATE::REDO);
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 2);
    mgr->processECommandRedoOnce();
    CHECK(logEquals(rec.redoLog, {"A", "B"}));
    CHECK(cmdB->getState() == ECommand::STATE::REDO);
    mgr->processECommandRedoOnce();
    CHECK(logEquals(rec.redoLog, {"A", "B", "C"}));
    CHECK(cmdC->getState() == ECommand::STATE::REDO);
    CHECK(mgr->getUndoCmdCount() == 3);
    CHECK(mgr->getRedoCmdCount() == 0);

    // 再次全量撤销 → 全量重做: 顺序仍一致(验证 redo 栈的压入顺序)。
    mgr->processECommandUndoOnce();
    mgr->processECommandUndoOnce();
    mgr->processECommandUndoOnce();
    CHECK(logEquals(rec.undoLog, {"C", "B", "A", "C", "B", "A"}));
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 3);

    mgr->processECommandRedoOnce();
    mgr->processECommandRedoOnce();
    mgr->processECommandRedoOnce();
    CHECK(logEquals(rec.redoLog, {"A", "B", "C", "A", "B", "C"}));
    CHECK(mgr->getUndoCmdCount() == 3);
    CHECK(mgr->getRedoCmdCount() == 0);
    CHECK(cmdA->getState() == ECommand::STATE::REDO);
    CHECK(cmdC->getState() == ECommand::STATE::REDO);

    mgr->clearHistory();
}

// 交替 undo/redo: 命令在 undo/redo 栈之间来回移动, 计数与执行顺序始终一致。
void testInterleavedUndoRedo()
{
    ECommandManager* mgr = ECommandManager::instance();
    mgr->clearHistory();

    CommandRecorder rec;
    ECommandPtr cmdA = makeCommandA(rec);
    ECommandPtr cmdB = makeCommandB(rec);
    ECommandPtr cmdC = makeCommandC(rec);
    mgr->pushECommand(cmdA);
    mgr->pushECommand(cmdB);
    mgr->pushECommand(cmdC);

    mgr->processECommandUndoOnce();   // undo C → (2,1)
    CHECK(logEquals(rec.undoLog, {"C"}));
    CHECK(mgr->getUndoCmdCount() == 2);
    CHECK(mgr->getRedoCmdCount() == 1);

    mgr->processECommandRedoOnce();   // redo C → (3,0)
    CHECK(logEquals(rec.redoLog, {"C"}));
    CHECK(mgr->getUndoCmdCount() == 3);
    CHECK(mgr->getRedoCmdCount() == 0);

    mgr->processECommandUndoOnce();   // undo C → (2,1)
    mgr->processECommandUndoOnce();   // undo B → (1,2)
    CHECK(logEquals(rec.undoLog, {"C", "C", "B"}));
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 2);

    mgr->processECommandRedoOnce();   // redo B → (2,1)
    CHECK(logEquals(rec.redoLog, {"C", "B"}));
    CHECK(mgr->getUndoCmdCount() == 2);
    CHECK(mgr->getRedoCmdCount() == 1);

    mgr->processECommandUndoOnce();   // undo B → (1,2)
    mgr->processECommandUndoOnce();   // undo A → (0,3)
    CHECK(logEquals(rec.undoLog, {"C", "C", "B", "B", "A"}));
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 3);

    mgr->processECommandRedoOnce();   // redo A → (1,2)
    mgr->processECommandRedoOnce();   // redo B → (2,1)
    mgr->processECommandRedoOnce();   // redo C → (3,0)
    CHECK(logEquals(rec.redoLog, {"C", "B", "A", "B", "C"}));
    CHECK(mgr->getUndoCmdCount() == 3);
    CHECK(mgr->getRedoCmdCount() == 0);
    CHECK(cmdA->getState() == ECommand::STATE::REDO);
    CHECK(cmdC->getState() == ECommand::STATE::REDO);

    mgr->clearHistory();
}

// 撤销后产生新命令: redo 栈被清空, 被撤销的命令不可再重做。
void testPushAfterUndoClearsRedo()
{
    ECommandManager* mgr = ECommandManager::instance();
    mgr->clearHistory();

    CommandRecorder rec;
    ECommandPtr cmdA = makeCommandA(rec);
    ECommandPtr cmdB = makeCommandB(rec);
    ECommandPtr cmdC = makeCommandC(rec);
    ECommandPtr cmdD = makeCommandD(rec);
    mgr->pushECommand(cmdA);
    mgr->pushECommand(cmdB);
    mgr->pushECommand(cmdC);

    mgr->processECommandUndoOnce();   // undo C → undo=2, redo=1
    mgr->processECommandUndoOnce();   // undo B → undo=1, redo=2
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 2);

    // 撤销后 push 新命令: redo 栈应被清空, B/C 不可再重做。
    mgr->pushECommand(cmdD);
    CHECK(mgr->getUndoCmdCount() == 2);
    CHECK(mgr->getRedoCmdCount() == 0);

    mgr->processECommandRedoOnce();
    CHECK(rec.redoLog.empty());
    CHECK(mgr->getUndoCmdCount() == 2);
    CHECK(mgr->getRedoCmdCount() == 0);

    // 后续 undo: D → A; 再 redo: A → D。
    mgr->processECommandUndoOnce();
    mgr->processECommandUndoOnce();
    CHECK(logEquals(rec.undoLog, {"C", "B", "D", "A"}));
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 2);

    mgr->processECommandRedoOnce();
    mgr->processECommandRedoOnce();
    CHECK(logEquals(rec.redoLog, {"A", "D"}));
    CHECK(mgr->getUndoCmdCount() == 2);
    CHECK(mgr->getRedoCmdCount() == 0);

    // B/C 已被丢弃在 redo 栈之外, 状态保持在上次 undo 后不再变化。
    CHECK(cmdA->getState() == ECommand::STATE::REDO);
    CHECK(cmdD->getState() == ECommand::STATE::REDO);
    CHECK(cmdB->getState() == ECommand::STATE::UNDO);
    CHECK(cmdC->getState() == ECommand::STATE::UNDO);

    mgr->clearHistory();
}

// 空命令入栈: 被忽略, 不影响 undo/redo 栈内容(不触发清空 redo 历史)。
void testPushNullCommand()
{
    ECommandManager* mgr = ECommandManager::instance();
    mgr->clearHistory();

    CommandRecorder rec;
    ECommandPtr cmdA = makeCommandA(rec);
    mgr->pushECommand(cmdA);
    mgr->processECommandUndoOnce();
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 1);

    mgr->pushECommand(ECommandPtr());
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 1);

    // redo 栈内容仍可正常重做。
    mgr->processECommandRedoOnce();
    CHECK(logEquals(rec.redoLog, {"A"}));
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 0);

    mgr->clearHistory();
}

// 单命令多委托 / 仅注册单向委托: 执行顺序、状态切换与栈计数均正确。
void testMultipleDelegatesPerCommand()
{
    ECommandManager* mgr = ECommandManager::instance();
    mgr->clearHistory();

    CommandRecorder rec;
    // multi: 两个 undo 委托 + 一个 redo 委托。
    ECommandPtr multi(new ECommand());
    multi->registUndoDelegate(EBind<&CommandRecorder::onUndoFirst>(&rec));
    multi->registUndoDelegate(EBind<&CommandRecorder::onUndoSecond>(&rec));
    multi->registRedoDelegate(EBind<&CommandRecorder::onRedoFirst>(&rec));
    // onlyUndo: 只有 undo 委托, 无 redo 委托。
    ECommandPtr onlyUndo(new ECommand());
    onlyUndo->registUndoDelegate(EBind<&CommandRecorder::onUndoA>(&rec));

    mgr->pushECommand(multi);
    mgr->pushECommand(onlyUndo);

    mgr->processECommandUndoOnce();
    CHECK(logEquals(rec.undoLog, {"A"}));
    CHECK(onlyUndo->getState() == ECommand::STATE::UNDO);

    mgr->processECommandUndoOnce();
    CHECK(logEquals(rec.undoLog, {"A", "first", "second"}));
    CHECK(multi->getState() == ECommand::STATE::UNDO);

    // redo: multi 执行 first; onlyUndo 无 redo 委托, 不改日志但仍切换状态与栈。
    mgr->processECommandRedoOnce();
    CHECK(logEquals(rec.redoLog, {"first"}));
    CHECK(multi->getState() == ECommand::STATE::REDO);

    mgr->processECommandRedoOnce();
    CHECK(logEquals(rec.redoLog, {"first"}));
    CHECK(onlyUndo->getState() == ECommand::STATE::REDO);
    CHECK(mgr->getUndoCmdCount() == 2);
    CHECK(mgr->getRedoCmdCount() == 0);

    mgr->clearHistory();
}

// clearHistory(打开/新建文档时调用): 清空两个栈并释放命令引用, 之后可正常复用。
void testClearHistory()
{
    ECommandManager* mgr = ECommandManager::instance();
    mgr->clearHistory();

    CommandRecorder rec;
    ECommandPtr cmdA = makeCommandA(rec);
    ECommandPtr cmdB = makeCommandB(rec);
    mgr->pushECommand(cmdA);
    mgr->pushECommand(cmdB);
    mgr->processECommandUndoOnce();
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 1);

    mgr->clearHistory();
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 0);
    // 栈中引用被释放, 只剩测试持有的局部引用。
    CHECK(cmdA->getRefCount() == 1);
    CHECK(cmdB->getRefCount() == 1);

    // 清空后 undo/redo 均为空操作。
    mgr->processECommandUndoOnce();
    mgr->processECommandRedoOnce();
    CHECK(logEquals(rec.undoLog, {"B"}));
    CHECK(rec.redoLog.empty());
    CHECK(mgr->getUndoCmdCount() == 0);
    CHECK(mgr->getRedoCmdCount() == 0);

    // 清空后仍可正常使用。
    mgr->pushECommand(cmdA);
    mgr->processECommandUndoOnce();
    mgr->processECommandRedoOnce();
    CHECK(logEquals(rec.undoLog, {"B", "A"}));
    CHECK(logEquals(rec.redoLog, {"A"}));
    CHECK(mgr->getUndoCmdCount() == 1);
    CHECK(mgr->getRedoCmdCount() == 0);

    mgr->clearHistory();
}

} // namespace

void testECommandManager()
{
    testECommandBasics();
    testManagerEmptyStacks();
    testSingleCommandUndoRedo();
    testUndoRedoOrder();
    testInterleavedUndoRedo();
    testPushAfterUndoClearsRedo();
    testPushNullCommand();
    testMultipleDelegatesPerCommand();
    testClearHistory();
}
