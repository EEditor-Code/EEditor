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
