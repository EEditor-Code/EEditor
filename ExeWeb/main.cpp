// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

// EEditor-open Web(WebAssembly) 宿主程序。
// Web 页面编辑场景只保留：菜单栏 / 工具栏 / 对象树(Hierarchy) / 属性面板(Inspector)。
// 使用 LibCommon + PluginUIImgui 的可移植面板 + PluginWebConfig（schema/config 驱动），
// 在浏览器中通过 Emscripten + WebGL2 + Dear ImGui(OpenGL3 后端) 渲染。
// 该文件仅在 EMSCRIPTEN 工具链构建时被编译（见顶层 CMakeLists.txt）。

#include <ECommonDefines.h>
#include <Document/EDocument.h>
#include <Document/EManager.h>
#include <Item/EModel.h>
#include <Thread/EMainThreadPolling.h>

#include "Ext/ImGUIActionHooks.h"
#include "Items/EUIMainWindowImgui.h"
#include "Items/EUIMenuImgui.h"
#include "Items/EUIPropertyImgui.h"
#include "Items/EUIToolBarImgui.h"
#include "Items/EUITreeImgui.h"
#include "Items/EUIVisitorTick.h"
#include "WebConfigModel.h"

#include <emscripten.h>

#include <string>
#include <utility>

namespace
{

EUIVisitorTickPtr g_visitor;

void webMainLoop()
{
    if (EMainThreadPolling::instance()->isExitRequested())
    {
        emscripten_cancel_main_loop();
        return;
    }

    // 处理主线程投递任务（例如后续 web 侧异步回调）
    EMainThreadPolling::instance()->update();

    EItemPtr uiRoot = EManager::instance()->getUIRoot();
    if (g_visitor != nullptr && uiRoot != nullptr)
    {
        // MainWindow.tickBegin(): 初始化 ImGui/WebGL2 并开始一帧 + DockSpace
        // 子项 tick(): ToolBar / Tree / Property / Menu
        // MainWindow.tickEnd(): ImGui::Render + OpenGL3 提交
        g_visitor->travelEItem(uiRoot);
    }
}

} // namespace

int main()
{
    // Web 编辑场景的最小 UI 对象树：
    // MainWindow → ToolBar / Tree / Property / Menu
    EUIMainWindowImguiPtr mainWindow(new EUIMainWindowImgui());
    mainWindow->addChild(EUIToolBarImguiPtr(new EUIToolBarImgui()));

    EUITreeImguiPtr tree(new EUITreeImgui());
    mainWindow->addChild(tree);

    EUIPropertyImguiPtr property(new EUIPropertyImgui());
    mainWindow->addChild(property);

    mainWindow->addChild(EUIMenuImguiPtr(new EUIMenuImgui()));

    EItemPtr uiRoot = EManager::instance()->getUIRoot();
    if (uiRoot != nullptr)
    {
        uiRoot->addChild(mainWindow);
    }

    g_visitor = new EUIVisitorTick();

    ELOG_INFO("EEditor ExeWeb (WebAssembly) started");

    // Web 编辑动作挂到工具栏/菜单：Pick Element / Apply / Reload + 状态文本
    WebConfigModel& webConfig = WebConfigModel::instance();
    PluginUIImgui::WebEditingHooks hooks;
    hooks.isPicking = [&webConfig]() { return webConfig.isPickMode(); };
    hooks.togglePick = [&webConfig]()
    {
        webConfig.setPickMode(!webConfig.isPickMode());
    };
    hooks.apply = [&webConfig]() { webConfig.applyChanges(); };
    hooks.reload = [&webConfig]() { webConfig.reloadFromDaemon(); };
    hooks.statusText = [&webConfig]()
    {
        std::string text = webConfig.isDirty() ? "Modified" : "Synced";
        if (webConfig.previewCount() > 0)
        {
            text += " · preview " + std::to_string(webConfig.previewCount());
        }
        else
        {
            text += " · no preview";
        }
        return text;
    };
    PluginUIImgui::setWebEditingHooks(std::move(hooks));

    // 创建文档模型：空树；schema/config 由 web_bridge.js 从 daemon 拉取后
    // 经 init 消息填充（WebConfigModel 会把参数建成 EItem 树并注册动态 meta）。
    EDocumentPtr document = EManager::instance()->newDocument();
    EModelPtr model = document != nullptr ? document->getTreeModel() : nullptr;
    if (model != nullptr)
    {
        EItemPtr root = model->getRoot();
        if (root != nullptr)
        {
            root->setName("Web Project");
        }
        tree->setModel(model);
        property->setModel(model);
        webConfig.attach(model, [tree](int itemId)
        {
            if (tree != nullptr)
            {
                tree->selectItemById(itemId);
            }
        });
    }
    else
    {
        ELOG_ERROR("ExeWeb: failed to create document model");
    }

    // fps=0 → 每个浏览器动画帧(requestAnimationFrame)执行一次。
    // simulate_infinite_loop=true 适配 Emscripten 的浏览器事件循环。
    emscripten_set_main_loop(webMainLoop, 0, EM_TRUE);
    return 0;
}
