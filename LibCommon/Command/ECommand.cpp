#include "ECommand.h"

ECommand::ECommand()
{
    this->m_state = ECommand::STATE::NORMAL;
}

ECommand::~ECommand()
{
}

void ECommand::setState(ECommand::STATE s)
{
    this->m_state = s;
}

ECommand::STATE ECommand::getState()
{
    return this->m_state;
}

void ECommand::registUndoDelegate(EDelegateUndoRedo e)
{
    this->m_delegateListUndo.push_back(e);
}

void ECommand::registRedoDelegate(EDelegateUndoRedo e)
{
    this->m_delegateListRedo.push_back(e);
}

void ECommand::executeUndo(ENode* item)
{
    for (auto& d : this->m_delegateListUndo)
    {
        if (d.has_target())
            d(item);
    }
}

void ECommand::executeRedo(ENode* item)
{
    for (auto& d : this->m_delegateListRedo)
    {
        if (d.has_target())
            d(item);
    }
}

void ECommand::setSerializedData(const std::vector<uint8_t>& data)
{
    m_serializedData = data;
}

const std::vector<uint8_t>& ECommand::getSerializedData() const
{
    return m_serializedData;
}

EString ECommand::getStrForDebug()
{
    EString infor = "ECommand's info:\n";
    infor += EString("state=") + std::to_string(this->m_state) + "\n";
    return infor;
}
