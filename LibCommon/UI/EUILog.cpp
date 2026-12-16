#include "EUILog.h"

EUILog::EUILog()
{
    setName("EUILog");
    m_type = "EUILog";
    m_dockWidget = nullptr;
}

EUILog::~EUILog()
{
}

EString EUILog::getType()
{
    return "EUILog";
}

void EUILog::setDockWidget(void* dock)
{
    m_dockWidget = dock;
}

void* EUILog::getDockWidget()
{
    return m_dockWidget;
}

void EUILog::setVisible(bool /*visible*/)
{
    // 基类不做处理；ImGui 子类可在需要时覆写。
}
