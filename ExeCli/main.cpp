// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include <ECommonDefines.h>
#include <Plugin/EPluginLoader.h>

#include <cstddef>
#include <iostream>

int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;

    std::cout << "EEditor ExeCli" << std::endl;
    ELOG_INFO("ExeCli started");

    // 加载 exe 目录下各插件子目录中的动态库，再执行插件生命周期回调。
    EPluginLoader* pluginLoader = EPluginLoader::instance();
    pluginLoader->loadPluginLibraries();
    pluginLoader->registPlugin();

    const size_t pluginCount = pluginLoader->getPluginSize();
    ELOG_INFO("ExeCli loaded %zu plugin(s)", pluginCount);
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

    return 0;
}
