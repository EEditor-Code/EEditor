#include "ECmdManager.h"

#include <cstddef>
#include <stack>

ECmdManager* ECmdManager::m_instance = NULL;

ECmdManager::~ECmdManager()
{
}

ECmdManager::ECmdManager()
{
}

ECmdManager* ECmdManager::instance()
{
    if (m_instance == NULL)
    {
        m_instance = new ECmdManager();
    }
    return m_instance;
}

void ECmdManager::undoOnce()
{
    if (this->m_stackCmdUndo.size() == 0)
    {
        ELOG_INFO("no command need to undo");
        return;
    }

    ECmdPtr cmd = this->m_stackCmdUndo.top();
    cmd->undo();

    this->m_stackCmdUndo.pop();
    this->m_stackCmdRedo.push(cmd);
}

void ECmdManager::redoOnce()
{
    if (this->m_stackCmdRedo.size() == 0)
    {
        ELOG_INFO("no command need to redo");
        return;
    }

    ECmdPtr cmd = this->m_stackCmdRedo.top();
    cmd->redo();

    this->m_stackCmdRedo.pop();
    this->m_stackCmdUndo.push(cmd);
}

void ECmdManager::pushECmd(ECmdPtr event)
{
    if (isSuppressed())
    {
        return; // 命令记录抑制期间忽略入栈(不影响已有栈)
    }
    if (event == nullptr)
    {
        ELOG_ERROR("event==null");
        return;
    }
    this->m_stackCmdUndo.push(event);
    while (!this->m_stackCmdRedo.empty())
        this->m_stackCmdRedo.pop();
}

void ECmdManager::clearHistory()
{
    m_stackCmdUndo = {};
    m_stackCmdRedo = {};
    ELOG_INFO("clearHistory: undo/redo cleared");
}

int ECmdManager::getUndoCmdCount() const
{
    return (int)this->m_stackCmdUndo.size();
}

int ECmdManager::getRedoCmdCount() const
{
    return (int)this->m_stackCmdRedo.size();
}

const std::stack<ECmdPtr>& ECmdManager::getUndoCmdStack() const
{
    return this->m_stackCmdUndo;
}

const std::stack<ECmdPtr>& ECmdManager::getRedoCmdStack() const
{
    return this->m_stackCmdRedo;
}

void ECmdManager::beginSuppress()
{
    ++m_suppressCount;
}

void ECmdManager::endSuppress()
{
    if (m_suppressCount > 0)
    {
        --m_suppressCount;
    }
}

bool ECmdManager::isSuppressed() const
{
    return m_suppressCount > 0;
}

void ECmdManager::printInfor()
{
    ELOG_INFO("----Start print ECmdManager's information----");
    ELOG_INFO("UndoStack.size=%zu", this->m_stackCmdUndo.size());
    ELOG_INFO("RedoStack.size=%zu", this->m_stackCmdRedo.size());
    ELOG_INFO("----End print ECmdManager's information----");
}
