// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "ImGUIActionHooks.h"

namespace PluginUIImgui
{

namespace
{

WebEditingHooks s_webEditingHooks;

} // namespace

void setWebEditingHooks(WebEditingHooks hooks)
{
    s_webEditingHooks = std::move(hooks);
}

const WebEditingHooks& webEditingHooks()
{
    return s_webEditingHooks;
}

} // namespace PluginUIImgui
