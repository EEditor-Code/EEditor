// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_PLUGIN_WEB_CONFIG_PANEL
#define H_PLUGIN_WEB_CONFIG_PANEL

#include <UI/EUIBase.h>

/** Web Config 面板：显示 daemon/preview 连接状态、dirty 状态，
 *  提供 Pick Element / Apply / Reload 操作。
 */
class WebConfigPanel : public EUIBase
{
public:
    WebConfigPanel();
    virtual ~WebConfigPanel();

    virtual void tick();
};

#endif // H_PLUGIN_WEB_CONFIG_PANEL
