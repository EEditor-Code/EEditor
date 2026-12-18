// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "EInternational.h"
#include <ECommonDefines.h>
#include <nlohmann/json.hpp>

#include <cstdlib>

EInternational* EInternational::m_instance = nullptr;

EInternational* EInternational::instance()
{
    if (m_instance == nullptr)
    {
        m_instance = new EInternational();
    }
    return m_instance;
}

EInternational::EInternational()
{
    resolveLanguage();
}

EInternational::~EInternational()
{
}

EString EInternational::normalizeLang(const EString& raw)
{
    if (raw.empty())
    {
        return "en";
    }
    EString low = raw;
    for (char& c : low)
    {
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    }
    if (low.rfind("zh", 0) == 0)   // zh / zh_CN / zh-CN / zh_TW 统一到 "zh"(当前只有简中一套表)
    {
        return "zh";
    }
    return low;
}

void EInternational::registerTable(const EString& pluginName, const EString& lang, const EResource& json)
{
    if (!json.isValid() || json.data.empty())
    {
        ELOG_ERROR("i18n: %s language table missing/empty", pluginName.c_str());
        return;
    }

    nlohmann::json root;
    try
    {
        root = nlohmann::json::parse(json.data.begin(), json.data.end());
    }
    catch (const std::exception& e)
    {
        ELOG_ERROR("i18n: %s table parse failed: %s", pluginName.c_str(), e.what());
        return;
    }

    EString useLang = !lang.empty() ? normalizeLang(lang)
                                    : normalizeLang(root.value("language", EString()));
    if (useLang.empty() || useLang == "en")
    {
        ELOG_ERROR("i18n: %s table language invalid (lang='%s', json='%s')",
                   pluginName.c_str(), lang.c_str(), root.value("language", EString("")).c_str());
        return;
    }

    std::map<EString, EString>& bucket = m_tables[useLang];
    size_t added = 0;
    size_t conflicts = 0;
    if (root.contains("entries") && root["entries"].is_array())
    {
        for (const auto& e : root["entries"])
        {
            const EString en = e.value("en", EString());
            const EString zh = e.value("zh", EString());
            if (en.empty() || zh.empty())
            {
                continue;   // 空 en 非法; 空 zh = 显式"不翻", 不建条目(查找自然回落原文)
            }
            auto it = bucket.find(en);
            if (it != bucket.end())
            {
                if (it->second != zh)
                {
                    ELOG_ERROR("i18n conflict: '%s' zh='%s'(where='%s') vs existing zh='%s'(where='%s'), keep first",
                               en.c_str(), zh.c_str(), e.value("where", EString("?")).c_str(),
                               it->second.c_str(), m_where.count(en) ? m_where[en].c_str() : "?");
                    ++conflicts;
                }
                continue;
            }
            bucket[en] = zh;
            m_where[en] = e.value("where", EString());
            ++added;
        }
    }

    ELOG_INFO("i18n: %s +%zu entries (lang=%s, conflicts=%zu, total=%zu)",
              pluginName.c_str(), added, useLang.c_str(), conflicts, entryCount());
}

EString EInternational::translate(const EString& en) const
{
    if (m_language == "en" || en.empty())
    {
        return en;
    }

    auto langIt = m_tables.find(m_language);
    if (langIt != m_tables.end())
    {
        auto it = langIt->second.find(en);
        if (it != langIt->second.end())
        {
            return it->second;
        }
    }

    if (m_missing.insert(en).second)
    {
        ELOG_DEBUG("i18n miss(%s): '%s'", m_language.c_str(), en.c_str());   // 每串只记一次
    }
    return en;
}

void EInternational::setLanguage(const EString& lang)
{
    m_language = normalizeLang(lang);
}

const EString& EInternational::getLanguage() const
{
    return m_language;
}

void EInternational::resolveLanguage()
{
    // 语言来源: EE_LANG 环境变量(自动化测试优先) > 默认英文
    const char* env = std::getenv("EE_LANG");
    if (env != nullptr && *env != '\0')
    {
        setLanguage(env);
        ELOG_INFO("i18n: language from EE_LANG = %s", m_language.c_str());
        return;
    }

    ELOG_INFO("i18n: language default = en");
}

EStringList EInternational::missing() const
{
    return EStringList(m_missing.begin(), m_missing.end());
}

size_t EInternational::entryCount() const
{
    size_t n = 0;
    for (const auto& kv : m_tables)
    {
        n += kv.second.size();
    }
    return n;
}
