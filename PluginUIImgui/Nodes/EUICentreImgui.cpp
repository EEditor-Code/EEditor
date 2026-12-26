// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "EUICentreImgui.h"

#include <Document/EManager.h>
#include <ECommonDefines.h>

#include "imgui.h"

#include <string>

EUICentreImgui::EUICentreImgui()
{
    // 每个 centre 使用唯一窗口 ID(### 后缀)，多个文档可同时作为中央区域 tab。
    const std::string id = std::to_string(getId());
    m_windowTitle = "Centre " + id + "###Centre_" + id;
}

EUICentreImgui::~EUICentreImgui() = default;

const EString& EUICentreImgui::getWindowTitle() const
{
    return m_windowTitle;
}

void EUICentreImgui::setDocument(const EDocumentPtr& document)
{
    m_document = document;
}

const EDocumentPtr& EUICentreImgui::getDocument() const
{
    return m_document;
}

bool EUICentreImgui::isClosed() const
{
    return !m_panel.isOpen();
}

void EUICentreImgui::tickBegin()
{
}

void EUICentreImgui::tick()
{
    // 窗口关闭时根节点的 tickBegin 已销毁 ImGui 上下文，本帧不再绘制。
    if (ImGui::GetCurrentContext() == nullptr)
    {
        return;
    }
    m_panel.draw(m_windowTitle.c_str());

    // 点击 tab 关闭按钮后不再处理激活事件：通知 EManager 关闭对应文档，
    // 由主窗口在下一帧移除本子项。
    if (!m_panel.isOpen())
    {
        ELOG_INFO("EUICentreImgui: close tab %s", m_windowTitle.c_str());
        EManager* manager = EManager::instance();
        if (manager != nullptr && m_document != nullptr)
        {
            manager->closeDocument(m_document);
        }
        return;
    }

    // 本 centre 被切换为当前选中 tab 时，同步 EManager 当前文档。
    if (m_panel.isActivated() && m_document != nullptr)
    {
        EManager* manager = EManager::instance();
        if (manager != nullptr
            && manager->getCurrentDocument() != m_document)
        {
            manager->switchDocument(m_document);
            ELOG_INFO("EUICentreImgui: switch document %p",
                      static_cast<void*>(m_document.get()));
        }
    }
}

void EUICentreImgui::tickEnd()
{
}
