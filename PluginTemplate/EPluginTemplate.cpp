// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "EPluginTemplate.h"

EPluginTemplate::EPluginTemplate() = default;

EPluginTemplate::~EPluginTemplate() = default;

EString EPluginTemplate::getName()
{
    return EString("PluginTemplate");
}

EString EPluginTemplate::getDescription()
{
    return EString("A default plugin that shows the simplest plugin code structure.");
}

void EPluginTemplate::registThis()
{
    // TODO: 反射生成链路接入后恢复：
    //   PluginTemplate_registItem_autogen();
    //   EItemManager::instance()->registerIcon(...);
    //   EI18n::instance()->registerTable(...);
    ELOG_INFO("EPluginTemplate is registered (open kernel: autogen/resource disabled)");
}

EPluginPtr EPluginExportFunction()
{
    return new EPluginTemplate;
}

void EPluginTemplate::afterInitThis()
{
    // open 版 LibCommon 尚无 EItemManager / 全局 item 树根；
    // 接入后再恢复插件根容器的幂等创建逻辑。
}
