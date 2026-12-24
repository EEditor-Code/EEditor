// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_PLUGIN_UI_IMGUI_PLUGIN_DIALOG
#define H_PLUGIN_UI_IMGUI_PLUGIN_DIALOG

#include <memory>

namespace PluginUIImgui
{

/**插件详情 Markdown 渲染器(imgui_md 子类, 定义见 ImGUIDialogPlugin.cpp)。*/
class PluginMarkdownRenderer;

/**插件列表对话框(模态): 列出已加载插件(名称/描述/依赖)。
 *  由 ImGUIMenu 的 Setting → Plugins 触发; 插件列表取自 LibCommon 的 EPluginLoader 单例。
 *  右侧详情用 imgui_md 渲染插件提供的 Markdown 文档(EPlugin::getMarkdownDocument),
 *  无文档时退回纯文本描述。
 *
 *  ⚠️ draw() 必须在与 open() 生效的同一 ID 作用域(主菜单栏窗口内)每帧调用:
 *     OpenPopup/BeginPopupModal 的 ID 按「当前窗口」计算, 跨窗口作用域不匹配。
 *     菜单点击后菜单自身即收起, 因此对话框的绘制不能放在 BeginMenu 块内。*/
class ImGUIDialogPlugin
{
public:
    ImGUIDialogPlugin();
    ~ImGUIDialogPlugin();

    /**请求打开对话框(下一帧 draw() 生效; 每次打开默认选中第一个插件)。*/
    void open();

    /**对话框当前是否处于打开/待打开状态。*/
    bool isOpen() const;

    /**绘制模态对话框(未打开时直接返回)。须在主菜单栏窗口作用域内每帧调用。*/
    void draw();

private:
    bool m_openRequested = false; ///< 菜单点击后请求打开, 由 draw() 消费
    bool m_visible = false;       ///< BeginPopupModal 的 p_open 状态
    int m_selectedIndex = 0;      ///< 左侧列表选中的插件下标

    std::unique_ptr<PluginMarkdownRenderer> m_markdown; ///< 详情区 Markdown 渲染器(imgui_md)
};

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_PLUGIN_DIALOG
