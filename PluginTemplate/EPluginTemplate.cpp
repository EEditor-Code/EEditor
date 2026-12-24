// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "EPluginTemplate.h"

#include <International/EInternational.h>
#include <PluginTemplate_autogen.hpp>
#include <PluginTemplateResource_autogen.h>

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

EString EPluginTemplate::getMarkdownDocument()
{
    EResource document = PluginTemplate_getResource("README.md");
    if (!document.isValid() || document.data.empty())
    {
        return EString();
    }
    return EString(reinterpret_cast<const char*>(document.data.data()),
                   document.data.size());
}

void EPluginTemplate::registThis()
{
    PluginTemplate_registItem_autogen();
    EInternational::instance()->registerTable(
        getName(), "zh", PluginTemplate_getResource("i18n_zh.json"));
    ELOG_INFO("EPluginTemplate is registered (i18n entries=%zu)",
              EInternational::instance()->entryCount());
}

EPluginPtr EPluginExportFunction()
{
    return new EPluginTemplate;
}

void EPluginTemplate::afterInitThis()
{
    // open 版 LibCommon 尚无 EManager / 全局 item 树根；
    // 接入后再恢复插件根容器的幂等创建逻辑。
}
