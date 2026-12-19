// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "Document/EManager.h"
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
        EModelPtr model = document->getTreeModel();
        if (model != nullptr)
        {
            EItemPtr root = model->getRoot();

            // 构建测试树：Tree Root → Scene(Assembly(Base/Arm), Camera), Lights(Sun)
            EItemPtr scene(new EItem());
            scene->setName("Scene");
            root->addChild(scene);

            EItemPtr assembly(new EItem());
            assembly->setName("SceneChild");
            scene->addChild(assembly);

            EItemPtr base(new EItem());
            base->setName("Base");
            assembly->addChild(base);

            EItemPtr arm(new EItem());
            arm->setName("Arm");
            assembly->addChild(arm);

            EItemPtr camera(new EItem());
            camera->setName("Camera");
            scene->addChild(camera);

            EItemPtr lights(new EItem());
            lights->setName("Lights");
            root->addChild(lights);

            EItemPtr sun(new EItem());
            sun->setName("Sun");
            lights->addChild(sun);

            // 默认加入 EItemDemo 演示对象（属性类型全覆盖演示类）。
            EItemPtr demo = EManager::instance()->newItem("EItemDemo");
            if (demo != nullptr)
            {
                demo->setName("EItemDemo");
                root->addChild(demo);
                ELOG_INFO("ExeUI test tree added EItemDemo id=%d", demo->getId());
            }
            else
            {
                ELOG_WARN("ExeUI test tree: create EItemDemo failed");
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
