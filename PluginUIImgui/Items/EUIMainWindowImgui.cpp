#include "EUIMainWindowImgui.h"

#include <Thread/EMainThreadPolling.h>

#include "imgui.h"

EUIMainWindowImgui::EUIMainWindowImgui() = default;

EUIMainWindowImgui::~EUIMainWindowImgui()
{
    m_imguiWindow.shutdown();
}

void EUIMainWindowImgui::tickBegin()
{
    if (m_closed)
    {
        return;
    }

    if (!m_imguiInitialized)
    {
        m_imguiInitialized = m_imguiWindow.initialize();
        if (!m_imguiInitialized)
        {
            m_closed = true;
            EMainThreadPolling::instance()->requestExit();
            return;
        }
    }

    if (!m_imguiWindow.beginFrame())
    {
        m_closed = true;
        m_imguiWindow.shutdown();
        m_imguiInitialized = false;
        EMainThreadPolling::instance()->requestExit();
        return;
    }

    m_frameStarted = true;
}

void EUIMainWindowImgui::tick()
{
    if (ImGui::GetCurrentContext() == nullptr)
    {
        return;
    }
    m_layout.draw();
}

void EUIMainWindowImgui::tickEnd()
{
    if (!m_frameStarted)
    {
        return;
    }

    m_imguiWindow.endFrame();
    m_frameStarted = false;
}
