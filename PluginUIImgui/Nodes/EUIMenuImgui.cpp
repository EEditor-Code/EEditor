#include "EUIMenuImgui.h"

#include "imgui.h"

EUIMenuImgui::EUIMenuImgui() = default;

EUIMenuImgui::~EUIMenuImgui() = default;

void EUIMenuImgui::tickBegin()
{
}

void EUIMenuImgui::tick()
{
    // 窗口关闭时根节点的 tickBegin 已销毁 ImGui 上下文，本帧不再绘制。
    if (ImGui::GetCurrentContext() == nullptr)
    {
        return;
    }
    m_imGuiMenu.draw();
}

void EUIMenuImgui::tickEnd()
{
}

void EUIMenuImgui::setOnVisibilityChanged(const EDelegate<void()>& delegate)
{
    m_imGuiMenu.setOnVisibilityChanged(delegate);
}

void EUIMenuImgui::setOnResetLayout(const EDelegate<void()>& delegate)
{
    m_imGuiMenu.setOnResetLayout(delegate);
}

bool EUIMenuImgui::isShowTree() const
{
    return m_imGuiMenu.isShowTree();
}

bool EUIMenuImgui::isShowProperty() const
{
    return m_imGuiMenu.isShowProperty();
}

bool EUIMenuImgui::isShowLog() const
{
    return m_imGuiMenu.isShowLog();
}
