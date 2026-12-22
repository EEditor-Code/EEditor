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
    if (!m_visible)
    {
        return;
    }
    m_panel.draw();
}

void EUIPropertyImgui::tickEnd()
{
}

void EUIPropertyImgui::setVisible(bool visible)
{
    m_visible = visible;
}

bool EUIPropertyImgui::isVisible() const
{
    return m_visible;
}

void EUIPropertyImgui::setModel(const EModelPtr& model)
{
    // 步骤 1：基类保存模型引用，保证绑定期间模型存活。
    EUIProperty::setModel(model);

    // 步骤 2：把模型交给 Ext 面板。
    m_panel.setModel(model);
}
