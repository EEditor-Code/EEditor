#include "test_plugin_loader.h"
#include "test_check.h"

#include <Plugin/EPlugin.h>
#include <Plugin/EPluginLoader.h>

#include <cstdio>

void testPluginLoader()
{
    EPluginLoader* loader = EPluginLoader::instance();

    // Windows 下扫描 exe 目录下的插件子目录；其他平台该函数暂为空实现，
    // 直接按名称加载（插件库位于 <exeDir>/PluginTemplate/）。
    loader->loadPluginLibraries();
#ifndef _WIN32
    if (loader->getPluginSize() == 0)
    {
        loader->loadPlugin("PluginTemplate");
    }
#endif

    if (loader->getPluginSize() == 0)
    {
        std::printf("Plugin loader found no plugin. exe dir must contain PluginTemplate/.\n");
    }
    CHECK(loader->getPluginSize() >= 1);

    EPluginPtr plugin = nullptr;
    for (size_t i = 0; i < loader->getPluginSize(); ++i)
    {
        EPluginPtr candidate = loader->getPlugin(i);
        if (candidate != nullptr && candidate->getName() == "PluginTemplate")
        {
            plugin = candidate;
            break;
        }
    }

    CHECK(plugin != nullptr);
    if (plugin != nullptr)
    {
        CHECK(plugin->getName() == "PluginTemplate");
        CHECK(!plugin->getDescription().empty());
    }

    // 触发 registThis → beforeInitThis → initThis → afterInitThis。
    // PluginTemplate 当前为空实现（autogen/EItemManager 未接入），只要求不崩溃。
    loader->registPlugin();
}
