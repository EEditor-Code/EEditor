#include "EUITreeImgui.h"

#include "imgui.h"

EUITreeImgui::EUITreeImgui() = default;

EUITreeImgui::~EUITreeImgui() = default;

void EUITreeImgui::tickBegin()
{
}

void EUITreeImgui::tick()
{
    // 窗口关闭时根节点的 tickBegin 已销毁 ImGui 上下文，本帧不再绘制。
    if (ImGui::GetCurrentContext() == nullptr)
    {
        return;
    }
    m_panel.draw();
}

void EUITreeImgui::tickEnd()
{
}
