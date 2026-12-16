#include "EUIPropertyImgui.h"

#include "imgui.h"

EUIPropertyImgui::EUIPropertyImgui() = default;

EUIPropertyImgui::~EUIPropertyImgui() = default;

void EUIPropertyImgui::tickBegin()
{
}

void EUIPropertyImgui::tick()
{
    // 窗口关闭时根节点的 tickBegin 已销毁 ImGui 上下文，本帧不再绘制。
    if (ImGui::GetCurrentContext() == nullptr)
    {
        return;
    }
    m_panel.draw();
}

void EUIPropertyImgui::tickEnd()
{
}
