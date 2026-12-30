#ifndef E_CMD_MANAGER_H
#define E_CMD_MANAGER_H 1

#include <stack>
#include <DefineLibCommon.h>
#include <ECommonDefines.h>
#include <Command/ECmd.h>

/**命令管理器(单例): 维护 undo/redo 命令栈。*/
class COMMON_DLL ECmdManager
{
public:
    ~ECmdManager();
    static ECmdManager* instance();

    void undoOnce();
    void redoOnce();

    void pushECmd(ECmdPtr event);

    /**清空 undo/redo 历史(打开/新建文档时用)。*/
    void clearHistory();

    int getUndoCmdCount() const;
    int getRedoCmdCount() const;

    /**获取 undo 栈(栈顶为最近一次操作), 供 UI 展示历史命令。*/
    const std::stack<ECmdPtr>& getUndoCmdStack() const;
    /**获取 redo 栈(栈顶为最近一次被撤销的操作), 供 UI 展示历史命令。*/
    const std::stack<ECmdPtr>& getRedoCmdStack() const;

    /**开始抑制命令记录(可嵌套): 抑制期间 pushECmd 直接忽略,
     *  用于初始化/批量构建/加载等不应进入撤销历史的操作。*/
    void beginSuppress();
    /**结束命令记录抑制(与 beginSuppress 配对)。*/
    void endSuppress();
    /**当前是否处于命令记录抑制状态。*/
    bool isSuppressed() const;

    void printInfor();

protected:
    std::stack<ECmdPtr> m_stackCmdUndo;
    std::stack<ECmdPtr> m_stackCmdRedo;

private:
    ECmdManager();
    static ECmdManager* m_instance;
    int m_suppressCount = 0; ///< 命令记录抑制嵌套深度(>0 表示抑制中)
};

/**RAII 命令记录抑制守卫: 构造时 beginSuppress, 析构时 endSuppress。*/
class ECmdSuppressScope
{
public:
    ECmdSuppressScope() { ECmdManager::instance()->beginSuppress(); }
    ~ECmdSuppressScope() { ECmdManager::instance()->endSuppress(); }
    ECmdSuppressScope(const ECmdSuppressScope&) = delete;
    ECmdSuppressScope& operator=(const ECmdSuppressScope&) = delete;
};

#endif // !E_CMD_MANAGER_H
