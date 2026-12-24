#ifndef E_COMMAND_MANAGER_H
#define E_COMMAND_MANAGER_H 1

#include <stack>
#include <DefineLibCommon.h>
#include <ECommonDefines.h>
#include <Command/ECommand.h>

/**命令管理器(单例): 维护 undo/redo 命令栈。*/
class COMMON_DLL ECommandManager
{
public:
    ~ECommandManager();
    static ECommandManager* instance();

    void processECommandUndoOnce();
    void processECommandRedoOnce();

    void pushECommand(ECommandPtr event);

    /**清空 undo/redo 历史(打开/新建文档时用)。*/
    void clearHistory();

    int getUndoCmdCount() const;
    int getRedoCmdCount() const;

    void printInfor();

protected:
    std::stack<ECommandPtr> m_stackCmdUndo;
    std::stack<ECommandPtr> m_stackCmdRedo;

private:
    ECommandManager();
    static ECommandManager* m_instance;
};

#endif // !E_COMMAND_MANAGER_H
