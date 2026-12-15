// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "EPluginUIImgui.h"

#include <Document/EManager.h>
#include "Items/EUIMainWindowImgui.h"
#include "Items/EUIMenuImgui.h"
#include "Items/EUIToolBarImgui.h"

EPluginUIImgui::EPluginUIImgui() = default;

EPluginUIImgui::~EPluginUIImgui() = default;

EString EPluginUIImgui::getName()
{
    return EString("PluginUIImgui");
}

EString EPluginUIImgui::getDescription()
{
    return EString("ImGui docking UI plugin with its own Win32/Vulkan window.");
}

void EPluginUIImgui::registThis()
{
    ELOG_INFO("EPluginUIImgui is registered");
}

void EPluginUIImgui::initThis()
{
    m_mainWindow = new EUIMainWindowImgui();

    // 先画工具栏、后画菜单：菜单下拉弹层需要位于工具栏之上。
    EUIToolBarImguiPtr toolBar(new EUIToolBarImgui());
    m_mainWindow->addChild(toolBar);

    EUIMenuImguiPtr menu(new EUIMenuImgui());
    m_mainWindow->addChild(menu);

    m_visitorTick = new EUIVisitorTick();

    EItemPtr uiRoot = EManager::instance()->getUIRoot();
    if (uiRoot != nullptr)
    {
        uiRoot->addChild(m_mainWindow);
    }

    m_timer.timeout = EBind<&EPluginUIImgui::onTimerTimeout>(this);
    m_timer.start(16);
}

void EPluginUIImgui::onTimerTimeout()
{
    if (m_mainWindow == nullptr || m_visitorTick == nullptr)
    {
        return;
    }

    m_visitorTick->travelEItem(m_mainWindow);
}

EPluginPtr EPluginExportFunction()
{
    return new EPluginUIImgui;
}
