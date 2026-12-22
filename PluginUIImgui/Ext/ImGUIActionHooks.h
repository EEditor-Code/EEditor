// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_PLUGIN_UI_IMGUI_ACTION_HOOKS
#define H_PLUGIN_UI_IMGUI_ACTION_HOOKS

#include <functional>
#include <string>

namespace PluginUIImgui
{

/** Web 编辑场景的工具栏/菜单动作钩子。
 *  ExeWeb 在启动时注册（Pick / Apply / Reload / 状态文本），
 *  未注册时工具栏与菜单不显示这些额外项（桌面插件不受影响）。*/
struct WebEditingHooks
{
    std::function<bool()> isPicking;
    std::function<void()> togglePick;
    std::function<void()> apply;
    std::function<void()> reload;
    std::function<std::string()> statusText;

    bool valid() const
    {
        return static_cast<bool>(togglePick)
            || static_cast<bool>(apply)
            || static_cast<bool>(reload);
    }
};

void setWebEditingHooks(WebEditingHooks hooks);
const WebEditingHooks& webEditingHooks();

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_ACTION_HOOKS
