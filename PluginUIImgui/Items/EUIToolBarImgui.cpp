#include "EUIToolBarImgui.h"

#include "imgui.h"

EUIToolBarImgui::EUIToolBarImgui() = default;

EUIToolBarImgui::~EUIToolBarImgui() = default;

void EUIToolBarImgui::tickBegin()
{
}

void EUIToolBarImgui::tick()
{
    // 窗口关闭时根节点的 tickBegin 已销毁 ImGui 上下文，本帧不再绘制。
    if (ImGui::GetCurrentContext() == nullptr)
    {
        return;
    }
    m_imguiToolBar.draw();
}

void EUIToolBarImgui::tickEnd()
{
}
