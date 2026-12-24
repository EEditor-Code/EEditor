// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef E_PLUGIN_H
#define E_PLUGIN_H

#include <DefineLibCommon.h>
#include <Variant/EString.h>

#include <string>
#include <vector>

/** 插件图标在图标注册表中的 key(与 EItem 类型名隔离)。
 *  注册方: 各插件 registThis() 里 registerIcon(EPluginIconKey(getName()), 资源);
 *  消费方: UI 的插件对话框按同一 key 取图标。 */
inline EString EPluginIconKey(const EString& pluginName)
{
    return EString("plugin:") + pluginName;
}

/**插件接口: 派生类实现名称/说明与生命周期钩子, 由 EPluginLoader 加载和驱动。*/
class EPlugin;
/**EPlugin 的裸指针别名(插件对象由 DLL/SO 导出函数创建)。*/
typedef EPlugin* EPluginPtr;
class COMMON_DLL EPlugin
{
public:
    typedef void* HandleDll;                          ///< DLL/SO 句柄
    typedef void* Fun_Address;                        ///< 导出函数地址
    typedef EPluginPtr (*Fun_EPluginExportFunction)();///< 插件导出函数签名

    EPlugin();
    virtual ~EPlugin();

    /**插件名(同时用作依赖名与图标 key)。*/
    virtual EString getName() = 0;
    /**插件说明(供 UI/日志显示)。*/
    virtual EString getDescription() = 0;
    /**获取插件文档(Markdown 原文, 可空; 供插件详情对话框等用 imgui_md 渲染)。*/
    virtual EString getMarkdownDocument();

    /**由 EPluginLoader 设置 DLL/SO 句柄。*/
    void setDllHandle(HandleDll dllHandle)
    {
        m_handleDll = dllHandle;
    }
    /**由 EPluginLoader 设置导出函数地址。*/
    void setFunEPluginExportFunction(Fun_Address funAddress)
    {
        m_fun = funAddress;
    }

    /**获取依赖的插件名列表。*/
    const std::vector<std::string>& getDependencies() const
    {
        return m_dependencies;
    }

    /**声明本插件依赖另一个插件; 由派生类在初始化时调用。*/
    void addDependencyPluginName(const EString& name);

    /**由 EPluginLoader 调用: 执行插件的注册逻辑(通常调用生成的 autogen 注册函数)。*/
    virtual void registThis();

    /**注册完成后、初始化前调用(可重写)。*/
    virtual void beforeInitThis();
    /**初始化插件(可重写); 在 registThis 与 beforeInitThis 之后调用。*/
    virtual void initThis();
    /**初始化完成后调用(可重写)。*/
    virtual void afterInitThis();

protected:
    HandleDll m_handleDll = nullptr;            ///< DLL/SO 句柄(由 loader 设置)
    Fun_Address m_fun = nullptr;                ///< 导出函数地址(由 loader 设置)
    std::vector<std::string> m_dependencies;    ///< 依赖的插件名列表
};

#endif // E_PLUGIN_H
