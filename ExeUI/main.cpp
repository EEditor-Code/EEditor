// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "Document/EManager.h"
#include <Command/ECmdManager.h>
#include <ECommonDefines.h>
#include <Plugin/EPluginLoader.h>
#include <Thread/EMainThreadPolling.h>

#include <chrono>
#include <cstddef>
#include <iostream>
#include <thread>

int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;

    std::cout << "EEditor ExeUI" << std::endl;
    ELOG_INFO("ExeUI started");

    EPluginLoader* pluginLoader = EPluginLoader::instance();
    pluginLoader->loadPluginLibraries();
    pluginLoader->registPlugin();

    const size_t pluginCount = pluginLoader->getPluginSize();
    ELOG_INFO("ExeUI loaded %zu plugin(s)", pluginCount);
    for (size_t i = 0; i < pluginCount; ++i)
    {
        EPluginPtr plugin = pluginLoader->getPlugin(i);
        if (plugin == nullptr)
        {
            continue;
        }
        ELOG_INFO("  plugin[%zu] %s: %s",
                  i,
                  plugin->getName().c_str(),
                  plugin->getDescription().c_str());
    }

    //new a EDocument, just for testing
    EDocumentPtr document = EManager::instance()->newDocument();
    if (document != nullptr)
    {
        // 初始测试树构建属于程序化初始化, 不进入 undo 历史。
        ECmdSuppressScope cmdSuppress;
        EModelPtr model = document->getTreeModel();
        if (model != nullptr)
        {
            ENodePtr root = model->getRoot();

            // 构建测试树：Tree Root → Scene(Assembly(Base/Arm), Camera), Lights(Sun)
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

            // 默认加入 ENodeDemo 演示对象（属性类型全覆盖演示类）。
            ENodePtr demo = EManager::instance()->newNode("ENodeDemo");
            if (demo != nullptr)
            {
                demo->setName("ENodeDemo");
                root->addChild(demo);
                ELOG_INFO("ExeUI test tree added ENodeDemo id=%d", demo->getId());
            }
            else
            {
                ELOG_WARN("ExeUI test tree: create ENodeDemo failed");
            }
        }
    }

    ELOG_INFO("ExeUI main loop started");
    EMainThreadPolling* polling = EMainThreadPolling::instance();
    while (!polling->isExitRequested())
    {
        polling->update();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    ELOG_INFO("ExeUI main loop exited");
    return 0;
}
