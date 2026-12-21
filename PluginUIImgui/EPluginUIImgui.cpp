// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "EPluginUIImgui.h"

#include <Document/EManager.h>
#include <PluginUIImgui_autogen.hpp>
#include "Items/EUICentreImgui.h"
#include "Items/EUILogImgui.h"
#include "Items/EUIMainWindowImgui.h"
#include "Items/EUIMenuImgui.h"
#include "Items/EUIPropertyImgui.h"
#include "Items/EUIToolBarImgui.h"
#include "Items/EUITreeImgui.h"

EPluginUIImgui::EPluginUIImgui() = default;

EPluginUIImgui::~EPluginUIImgui()
{
    EManager* manager = EManager::instance();
    if (manager != nullptr && m_newDocumentRegId >= 0)
    {
        manager->unregistDelegateNewDocument(m_newDocumentRegId);
        m_newDocumentRegId = -1;
    }
}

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
    PluginUIImgui_registItem_autogen();
    ELOG_INFO("EPluginUIImgui is registered");
}

void EPluginUIImgui::initThis()
{
    m_mainWindow = new EUIMainWindowImgui();

    // 子节点顺序：ToolBar → Tree → Property → Log → Menu。
    // MainWindow 的 tickBegin 已创建 DockSpace；Menu 放最后，保证下拉弹层在最上层。
    EUIToolBarImguiPtr toolBar(new EUIToolBarImgui());
    m_mainWindow->addChild(toolBar);

    m_tree = new EUITreeImgui();
    m_mainWindow->addChild(m_tree);

    m_property = new EUIPropertyImgui();
    m_mainWindow->addChild(m_property);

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

    m_newDocumentRegId = EManager::instance()->registDelegateNewDocument(
        EBind<&EPluginUIImgui::onNewDocument>(this));
}

void EPluginUIImgui::onNewDocument(const EDocumentPtr& document)
{
    ELOG_INFO("EPluginUIImgui::onNewDocument document=%p",
              static_cast<void*>(document.get()));

    if (document == nullptr)
    {
        return;
    }

    if (m_mainWindow != nullptr)
    {
        // 每次新建文档都创建一个新的中央区域对象并挂到主窗口下。
        EUICentreImguiPtr centre(new EUICentreImgui());
        m_mainWindow->addChild(centre);
        ELOG_INFO("EPluginUIImgui::onNewDocument add EUICentreImgui");
    }

    if (m_tree != nullptr)
    {
        m_tree->setModel(document->getTreeModel());
    }
    if (m_property != nullptr)
    {
        m_property->setModel(document->getTreeModel());
    }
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
