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
    if (!m_visible)
    {
        return;
    }
    m_panel.draw();
}

void EUITreeImgui::tickEnd()
{
}

void EUITreeImgui::setVisible(bool visible)
{
    m_visible = visible;
}

bool EUITreeImgui::isVisible() const
{
    return m_visible;
}

void EUITreeImgui::setModel(const EModelPtr& model)
{
    // 步骤 1：基类保存模型引用，保证绑定期间模型存活。
    EUITree::setModel(model);

    // 步骤 2：把模型交给 Ext 面板，面板按模型树绘制。
    m_panel.setModel(model);

    // 步骤 3：打印绑定结果便于验证。
    ELOG_INFO("EUITreeImgui::setModel root=%p",
              model != nullptr
                  ? static_cast<void*>(model->getRoot().get())
                  : nullptr);
}
