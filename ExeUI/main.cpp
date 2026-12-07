// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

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
