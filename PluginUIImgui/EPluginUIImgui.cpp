// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "EPluginUIImgui.h"

#include <Document/EManager.h>
#include "Items/EUILogImgui.h"
#include "Items/EUIMainWindowImgui.h"
#include "Items/EUIMenuImgui.h"
#include "Items/EUIPropertyImgui.h"
#include "Items/EUIToolBarImgui.h"
#include "Items/EUITreeImgui.h"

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

    // 子节点顺序：ToolBar → Tree → Property → Log → Menu。
    // MainWindow 的 tickBegin 已创建 DockSpace；Menu 放最后，保证下拉弹层在最上层。
    EUIToolBarImguiPtr toolBar(new EUIToolBarImgui());
    m_mainWindow->addChild(toolBar);

    EUITreeImguiPtr tree(new EUITreeImgui());
    m_mainWindow->addChild(tree);

    EUIPropertyImguiPtr property(new EUIPropertyImgui());
    m_mainWindow->addChild(property);

    EUILogImguiPtr log(new EUILogImgui());
    m_mainWindow->addChild(log);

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
