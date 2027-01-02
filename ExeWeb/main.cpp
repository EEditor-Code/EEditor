// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

// EEditor-open Web(WebAssembly) 宿主程序。
// Emscripten 环境不支持按需加载插件：PluginUIImgui / PluginTemplate 的源码由
// ExeWeb/CMakeLists.txt 静态编入，这里直接调用改名后的出口函数创建插件并登记到
// EPluginLoader，再走与桌面一致的 registThis → beforeInitThis → initThis → afterInitThis 生命周期。
// 在浏览器中通过 Emscripten + WebGL2 + Dear ImGui(OpenGL3 后端) 渲染。

#include <Command/ECmdManager.h>
#include <Document/EDocument.h>
#include <Document/EManager.h>
#include <ECommonDefines.h>
#include <Node/EModel.h>
#include <Plugin/EPlugin.h>
#include <Plugin/EPluginLoader.h>
#include <Thread/EMainThreadPolling.h>

#include <emscripten.h>

namespace
{

// 静态链接进 ExeWeb 的插件出口函数：CMake 中已把两个插件的 EPluginExportFunction
// 分别改名为 PluginUIImgui_ExportFunction / PluginTemplate_ExportFunction。
extern "C" EPluginPtr PluginUIImgui_ExportFunction();
extern "C" EPluginPtr PluginTemplate_ExportFunction();

/**静态登记插件：直接调用改名后的出口函数创建对象，再统一走 EPluginLoader 的生命周期。*/
void loadStaticPlugins()
{
    EPluginLoader* loader = EPluginLoader::instance();
    loader->loadPlugin(PluginUIImgui_ExportFunction());
    loader->loadPlugin(PluginTemplate_ExportFunction());
    loader->registPlugin();
}

void webMainLoop()
{
    if (EMainThreadPolling::instance()->isExitRequested())
    {
        emscripten_cancel_main_loop();
        return;
    }

    // 处理主线程投递任务与轮询委托(PluginUIImgui 的按需渲染调度挂在这里)。
    EMainThreadPolling::instance()->update();
}

/**与 ExeUI 一致的示例对象树，便于在浏览器中查看树/属性/Undo 等界面效果。*/
void buildDemoScene(const EDocumentPtr& document)
{
    if (document == nullptr)
    {
        return;
    }
    EModelPtr model = document->getTreeModel();
    if (model == nullptr)
    {
        return;
    }
    ENodePtr root = model->getRoot();
    if (root == nullptr)
    {
        return;
    }

    // 初始测试树构建属于程序化初始化, 不进入 undo 历史。
    ECmdSuppressScope cmdSuppress;
    root->setName("Web Project");

    ENodePtr scene(new ENode());
    scene->setName("Scene");
    root->addChild(scene);

    ENodePtr assembly(new ENode());
    assembly->setName("SceneChild");
    scene->addChild(assembly);

    ENodePtr base(new ENode());
    base->setName("Base");
    assembly->addChild(base);

    ENodePtr arm(new ENode());
    arm->setName("Arm");
    assembly->addChild(arm);

    ENodePtr camera(new ENode());
    camera->setName("Camera");
    scene->addChild(camera);

    ENodePtr lights(new ENode());
    lights->setName("Lights");
    root->addChild(lights);

    ENodePtr sun(new ENode());
    sun->setName("Sun");
    lights->addChild(sun);

    // PluginTemplate 已注册 ENodeDemo 类型，默认加入演示对象。
    ENodePtr demo = EManager::instance()->newNode("ENodeDemo");
    if (demo != nullptr)
    {
        demo->setName("ENodeDemo");
        root->addChild(demo);
        ELOG_INFO("ExeWeb demo tree added ENodeDemo id=%d", demo->getId());
    }
    else
    {
        ELOG_WARN("ExeWeb demo tree: create ENodeDemo failed");
    }
}

} // namespace

int main()
{
    ELOG_INFO("EEditor ExeWeb (WebAssembly) started");

    loadStaticPlugins();

    EPluginLoader* loader = EPluginLoader::instance();
    const size_t pluginCount = loader->getPluginSize();
    ELOG_INFO("ExeWeb loaded %zu static plugin(s)", pluginCount);
    for (size_t i = 0; i < pluginCount; ++i)
    {
        EPluginPtr plugin = loader->getPlugin(i);
        if (plugin == nullptr)
        {
            continue;
        }
        ELOG_INFO("  plugin[%zu] %s: %s",
                  i,
                  plugin->getName().c_str(),
                  plugin->getDescription().c_str());
    }

    EDocumentPtr document = EManager::instance()->newDocument();
    if (document == nullptr)
    {
        ELOG_ERROR("ExeWeb: failed to create document");
    }
    else
    {
        buildDemoScene(document);
    }

    ELOG_INFO("ExeWeb main loop started");
    // fps=0 → 每个浏览器动画帧(requestAnimationFrame)执行一次。
    // simulate_infinite_loop=true 适配 Emscripten 的浏览器事件循环。
    emscripten_set_main_loop(webMainLoop, 0, EM_TRUE);
    return 0;
}
