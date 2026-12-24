#include "ECommandManager.h"

#include <cstddef>
#include <stack>

ECommandManager* ECommandManager::m_instance = NULL;

ECommandManager::~ECommandManager()
{
}

ECommandManager::ECommandManager()
{
}

ECommandManager* ECommandManager::instance()
{
    if (m_instance == NULL)
    {
        m_instance = new ECommandManager();
    }
    return m_instance;
}

void ECommandManager::processECommandUndoOnce()
{
    if (this->m_stackCmdUndo.size() == 0)
    {
        ELOG_INFO("no command need to undo");
        return;
    }

    ECommandPtr cmd = this->m_stackCmdUndo.top();
    cmd->setState(ECommand::STATE::UNDO);
    cmd->executeUndo(cmd.get());

    this->m_stackCmdUndo.pop();
    this->m_stackCmdRedo.push(cmd);
}

void ECommandManager::processECommandRedoOnce()
{
    if (this->m_stackCmdRedo.size() == 0)
    {
        ELOG_INFO("no command need to redo");
        return;
    }

    ECommandPtr cmd = this->m_stackCmdRedo.top();
    cmd->setState(ECommand::STATE::REDO);
    cmd->executeRedo(cmd.get());

    this->m_stackCmdRedo.pop();
    this->m_stackCmdUndo.push(cmd);
}

void ECommandManager::pushECommand(ECommandPtr event)
{
    if (event == nullptr)
    {
        ELOG_ERROR("event==null");
        return;
    }
    this->m_stackCmdUndo.push(event);
    while (!this->m_stackCmdRedo.empty())
        this->m_stackCmdRedo.pop();
}

void ECommandManager::clearHistory()
{
    m_stackCmdUndo = {};
    m_stackCmdRedo = {};
    ELOG_INFO("clearHistory: undo/redo cleared");
}

int ECommandManager::getUndoCmdCount() const
{
    return (int)this->m_stackCmdUndo.size();
}

int ECommandManager::getRedoCmdCount() const
{
    return (int)this->m_stackCmdRedo.size();
}

void ECommandManager::printInfor()
{
    ELOG_INFO("----Start print ECommandManager's information----");
    ELOG_INFO("UndoStack.size=%zu", this->m_stackCmdUndo.size());
    ELOG_INFO("RedoStack.size=%zu", this->m_stackCmdRedo.size());
    ELOG_INFO("----End print ECommandManager's information----");
}
