#include "EUILogImgui.h"

#include "imgui.h"

EUILogImgui::EUILogImgui() = default;

EUILogImgui::~EUILogImgui() = default;

void EUILogImgui::tickBegin()
{
}

void EUILogImgui::tick()
{
    // 窗口关闭时根节点的 tickBegin 已销毁 ImGui 上下文，本帧不再绘制。
    if (ImGui::GetCurrentContext() == nullptr)
    {
        return;
    }
    m_panel.draw();
}

void EUILogImgui::tickEnd()
{
}
