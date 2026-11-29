// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef E_PLUGIN_LOADER_H
#define E_PLUGIN_LOADER_H

#include <DefineLibCommon.h>
#include "EPlugin.h"

#include <cstddef>
#include <vector>

struct EPluginLoaderData;
/**插件加载器(单例): 枚举 exe 目录下的插件库, 创建插件对象并驱动生命周期回调。
 *  参考 osgDB 的 DynamicLibrary 实现。*/
class COMMON_DLL EPluginLoader
{
public:
    static EPluginLoader* instance();

    /**阶段 1: 加载 DLL/SO 并调用导出函数创建插件对象, 不触发生命周期回调
     *  (可在 QApplication 构造之前调用)。*/
    void loadPluginLibraries();
    /**阶段 2: 依次调用 registThis → beforeInitThis → initThis → afterInitThis
     *  (应在 QApplication 构造之后调用)。*/
    void registPlugin();
    /**加载单个插件: 查找库文件、取导出函数、创建对象并加入列表。*/
    void loadPlugin(const char* pluginName);
    /**直接登记一个已创建的插件对象。*/
    void loadPlugin(EPluginPtr plugin);
    /**加载动态库并解析插件导出函数。*/
    bool loadLibrary(const char* libFileName, EPlugin::HandleDll& outHandle, EPlugin::Fun_Address& outFun);

    /*TODO: 是否需要提供 unloadPlugin?*/

    /**获取已加载插件数量。*/
    size_t getPluginSize();
    /**按索引获取插件; 越界返回 nullptr。*/
    EPluginPtr getPlugin(size_t index);

protected:
    EPluginLoader();
    virtual ~EPluginLoader();

    static EPluginLoader* m_instance;
    std::vector<EPluginPtr> m_pluginList;
    EPluginLoaderData* m_data;
};

#endif // E_PLUGIN_LOADER_H
