#include "EUIMainWindowImgui.h"

#include <Thread/EMainThreadPolling.h>
#include "EUICentreImgui.h"

#include <string>
#include <vector>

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

    // 移除已点击关闭按钮的 centre 子项(在子项绘制遍历前处理，避免遍历中改子树)。
    for (size_t i = getChildCount(); i > 0; --i)
    {
        ENodePtr child = getChild(static_cast<int>(i - 1));
        EUICentreImgui* centre = dynamic_cast<EUICentreImgui*>(child.get());
        if (centre != nullptr && centre->isClosed())
        {
            removeChild(static_cast<int>(i - 1));
        }
    }

    // 收集所有 EUICentreImgui 子对象的窗口名，通知主窗口停靠到中心区域 tab。
    std::vector<std::string> centreWindows;
    for (size_t i = 0; i < getChildCount(); ++i)
    {
        ENodePtr child = getChild(static_cast<int>(i));
        EUICentreImgui* centre = dynamic_cast<EUICentreImgui*>(child.get());
        if (centre != nullptr)
        {
            centreWindows.push_back(centre->getWindowTitle());
        }
    }
    m_imguiWindow.setCentreWindows(centreWindows);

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
    // 不再绘制布局，布局已由 ImGUIMainWindow::beginFrame 创建。
}

void EUIMainWindowImgui::setDrawCallback(std::function<void()> callback)
{
    m_imguiWindow.setDrawCallback(std::move(callback));
}

void EUIMainWindowImgui::resetLayout()
{
    m_imguiWindow.resetLayout();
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
