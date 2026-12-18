// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef E_INTERNATIONAL_H
#define E_INTERNATIONAL_H

#include <DefineLibCommon.h>
#include <Variant/EString.h>
#include <Resource/EResource.h>

#include <map>
#include <set>

/**
 * @brief 轻量本地化查表器(英文基准 → 目标语言; LibCommon, 无 UI 框架依赖)
 *
 * 数据: 各插件 Resource/i18n_<lang>.json(pyResource.py 编进插件 DLL 字节数组),
 * 插件在 registThis 里 registerTable 注册; 表按语言分桶, 查找键 = 英文原文
 * (要求全 app 唯一)。
 *
 * 约定(重要):
 * - 英文基准就是源码里写的文本本身(en 不需要表); translate 在语言=en 或未命中时原样返回
 * - 漏译诊断: 非 en 语言下未命中的 en 收进 missing 集合(供日志/RPC 拉取补表)
 *
 * JSON 格式(每插件一份, 如 PluginTemplate/Resource/i18n_zh.json):
 * { "plugin": "PluginTemplate", "language": "zh",
 *   "entries": [ {"en": "Show Lines", "where": "3D 菜单复选框", "zh": "显示线框"} ] }
 * where 仅人读注释 + 冲突诊断, 不参与查找; 同 en 不同 zh → 报错日志, 首条生效。
 *
 * 线程: registerTable/resolveLanguage 在启动单线程期完成; translate 只读表(漏译记录
 * 假定与 UI 同线程调用)。
 */
class COMMON_DLL EInternational
{
public:
    static EInternational* instance();

    /**注册插件的语言表(JSON 字节); lang 为空时取 JSON 内 "language" 字段*/
    void registerTable(const EString& pluginName, const EString& lang, const EResource& json);

    /**翻译: 语言=en 或未命中 → 原样返回 en*/
    EString translate(const EString& en) const;

    /**设置当前语言("en"/"zh"/…; "zh_CN"/"zh-CN" 归一为 "zh")*/
    void setLanguage(const EString& lang);
    const EString& getLanguage() const;

    /**语言来源: EE_LANG 环境变量 > "en"(构造函数自动执行一次; 显式 setLanguage 会覆盖)*/
    void resolveLanguage();

    /**漏译清单(非 en 语言期间 translate 未命中的唯一 en, 字典序)*/
    EStringList missing() const;
    /**已加载的条目总数(全部语言桶)*/
    size_t entryCount() const;

private:
    EInternational();
    ~EInternational();
    EInternational(const EInternational&) = delete;
    EInternational& operator=(const EInternational&) = delete;

    /**语言码归一: 小写化; "zh*" → "zh"; 空 → "en"*/
    static EString normalizeLang(const EString& raw);

    static EInternational* m_instance;

    std::map<EString, std::map<EString, EString>> m_tables;  // lang -> (en -> 译文)
    std::map<EString, EString> m_where;                      // en -> where(诊断用)
    EString m_language = "en";
    mutable std::set<EString> m_missing;                     // 非 en 期间未命中的 en
};

#endif // E_INTERNATIONAL_H
