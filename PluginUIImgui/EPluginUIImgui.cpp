// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "EPluginUIImgui.h"

#include <Document/EManager.h>
#include <Thread/EMainThreadPolling.h>
#include <PluginUIImgui_autogen.hpp>
#include <PluginUIImguiResource_autogen.h>
#include "Nodes/EUICentreImgui.h"
#include "Nodes/EUILogImgui.h"
#include "Nodes/EUIMainWindowImgui.h"
#include "Nodes/EUIMenuImgui.h"
#include "Nodes/EUIPropertyImgui.h"
#include "Nodes/EUIToolBarImgui.h"
#include "Nodes/EUITreeImgui.h"

EPluginUIImgui::EPluginUIImgui() = default;

EPluginUIImgui::~EPluginUIImgui()
{
    if (m_pollingRegId >= 0)
    {
        EMainThreadPolling::instance()->unregistDelegate(m_pollingRegId);
        m_pollingRegId = -1;
    }

    EManager* manager = EManager::instance();
    if (manager != nullptr && m_newDocumentRegId >= 0)
    {
        manager->unregistDelegateNewDocument(m_newDocumentRegId);
        m_newDocumentRegId = -1;
    }
    if (manager != nullptr && m_switchDocumentRegId >= 0)
    {
        manager->unregistDelegateSwitchDocument(m_switchDocumentRegId);
        m_switchDocumentRegId = -1;
    }
    if (manager != nullptr && m_closeDocumentRegId >= 0)
    {
        manager->unregistDelegateCloseDocument(m_closeDocumentRegId);
        m_closeDocumentRegId = -1;
    }
}

EString EPluginUIImgui::getName()
{
    return EString("PluginUIImgui");
}

EString EPluginUIImgui::getDescription()
{
    return EString("ImGui docking UI plugin hosted in a VSG + vsgImGui window.");
}

EString EPluginUIImgui::getMarkdownDocument()
{
    EResource document = PluginUIImgui_getResource("README.md");
    if (!document.isValid() || document.data.empty())
    {
        return EString();
    }
    return EString(reinterpret_cast<const char*>(document.data.data()),
                   document.data.size());
}

void EPluginUIImgui::registThis()
{
    PluginUIImgui_registNode_autogen();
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

    m_log = new EUILogImgui();
    m_mainWindow->addChild(m_log);

    m_menu = new EUIMenuImgui();
    m_mainWindow->addChild(m_menu);

    m_visitorTick = new EUIVisitorTick();

    // vsgImGui 在 RenderImGui 回调中已开启 ImGui 帧；在此回调中通过 visitor
    // 遍历主窗口子节点，触发各面板的 tick/tickEnd 绘制。
    m_mainWindow->setDrawCallback([this]()
    {
        if (m_mainWindow == nullptr || m_visitorTick == nullptr)
        {
            return;
        }
        for (size_t i = 0; i < m_mainWindow->getChildCount(); ++i)
        {
            ENodePtr child = m_mainWindow->getChild(static_cast<int>(i));
            if (child != nullptr)
            {
                m_visitorTick->travelENode(child);
            }
        }
    });

    ENodePtr uiRoot = EManager::instance()->getUIRoot();
    if (uiRoot != nullptr)
    {
        uiRoot->addChild(m_mainWindow);
    }

    // 按需渲染: 不再用 16ms 定时器固定出帧, 改为复用宿主主循环(EMainThreadPolling)
    // 的轮询委托, 每轮泵事件并仅在需要时推进一帧。
    m_pollingRegId = EMainThreadPolling::instance()->registDelegate(
        EBind<&EPluginUIImgui::onPollingTick>(this));

    m_newDocumentRegId = EManager::instance()->registDelegateNewDocument(
        EBind<&EPluginUIImgui::onNewDocument>(this));
    m_switchDocumentRegId = EManager::instance()->registDelegateSwitchDocument(
        EBind<&EPluginUIImgui::onSwitchDocument>(this));
    m_closeDocumentRegId = EManager::instance()->registDelegateCloseDocument(
        EBind<&EPluginUIImgui::onCloseDocument>(this));

    // Windows 菜单勾选变化 → 控制面板显隐；Reset Layout → 重建默认停靠布局。
    if (m_menu != nullptr)
    {
        m_menu->setOnVisibilityChanged(
            EBind<&EPluginUIImgui::onMenuVisibilityChanged>(this));
        m_menu->setOnResetLayout(
            EBind<&EPluginUIImgui::onMenuResetLayout>(this));
    }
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
        centre->setDocument(document);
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
    if (m_mainWindow != nullptr)
    {
        m_mainWindow->requestRedraw();
    }
}

void EPluginUIImgui::onSwitchDocument(const EDocumentPtr& document)
{
    ELOG_INFO("EPluginUIImgui::onSwitchDocument document=%p",
              static_cast<void*>(document.get()));

    if (document == nullptr)
    {
        return;
    }

    if (m_tree != nullptr)
    {
        m_tree->setModel(document->getTreeModel());
    }
    if (m_property != nullptr)
    {
        m_property->setModel(document->getTreeModel());
    }
    if (m_mainWindow != nullptr)
    {
        m_mainWindow->requestRedraw();
    }
}

void EPluginUIImgui::onCloseDocument(const EDocumentPtr& document)
{
    ELOG_INFO("EPluginUIImgui::onCloseDocument document=%p",
              static_cast<void*>(document.get()));

    EManager* manager = EManager::instance();
    if (manager == nullptr)
    {
        return;
    }

    // 关闭后按 EManager 当前文档刷新树面板与属性面板；
    // 没有剩余文档时直接传 nullptr 清空两个面板内容。
    EDocumentPtr currentDocument = manager->getCurrentDocument();
    if (currentDocument == nullptr)
    {
        if (m_tree != nullptr)
        {
            m_tree->setModel(nullptr);
        }
        if (m_property != nullptr)
        {
            m_property->setModel(nullptr);
        }
        if (m_mainWindow != nullptr)
        {
            m_mainWindow->requestRedraw();
        }
        return;
    }

    const EModelPtr currentModel = currentDocument->getTreeModel();
    if (m_tree != nullptr)
    {
        m_tree->setModel(currentModel);
    }
    if (m_property != nullptr)
    {
        m_property->setModel(currentModel);
    }
    if (m_mainWindow != nullptr)
    {
        m_mainWindow->requestRedraw();
    }
}

void EPluginUIImgui::onMenuVisibilityChanged()
{
    if (m_menu == nullptr)
    {
        return;
    }

    if (m_tree != nullptr)
    {
        m_tree->setVisible(m_menu->isShowTree());
    }
    if (m_property != nullptr)
    {
        m_property->setVisible(m_menu->isShowProperty());
    }
    if (m_log != nullptr)
    {
        m_log->setVisible(m_menu->isShowLog());
    }
    if (m_mainWindow != nullptr)
    {
        m_mainWindow->requestRedraw();
    }
}

void EPluginUIImgui::onMenuResetLayout()
{
    if (m_mainWindow != nullptr)
    {
        m_mainWindow->resetLayout();
    }
}

void EPluginUIImgui::onPollingTick()
{
    if (m_mainWindow == nullptr)
    {
        return;
    }

    // 按需渲染调度: 泵窗口事件 -> 判定是否需要出帧 -> 需要时走现有帧流程。
    m_mainWindow->pollFrame();
}

EPluginPtr EPluginExportFunction()
{
    return new EPluginUIImgui;
}
