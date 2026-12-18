#include "test_i18n.h"
#include "test_check.h"

#include <International/EInternational.h>
#include <Resource/EResource.h>

#include <cstring>

namespace
{

EResource makeJsonResource(const char* json)
{
    return EResource::fromMemory(
        reinterpret_cast<const unsigned char*>(json), std::strlen(json), "json");
}

} // namespace

void testI18n()
{
    EInternational* i18n = EInternational::instance();
    const size_t before = i18n->entryCount();

    // 相对计数：单例可能已被其他用例/插件注册过表
    const char* table =
        "{\"plugin\":\"TestI18n\",\"language\":\"zh\",\"entries\":["
        "{\"en\":\"UnitTest Open\",\"where\":\"test\",\"zh\":\"打开\"},"
        "{\"en\":\"UnitTest Save\",\"where\":\"test\",\"zh\":\"保存\"},"
        "{\"en\":\"UnitTest Skip\",\"where\":\"test\",\"zh\":\"\"}]}";
    i18n->registerTable("TestI18n", "", makeJsonResource(table));
    CHECK(i18n->entryCount() == before + 2);   // 空 zh 条目不建条目

    i18n->setLanguage("zh_CN");
    CHECK(i18n->getLanguage() == "zh");
    CHECK(i18n->translate("UnitTest Open") == "打开");
    CHECK(i18n->translate("UnitTest Save") == "保存");

    const EString missingKey = "UnitTest Missing";
    CHECK(i18n->translate(missingKey) == missingKey);
    bool foundMissing = false;
    for (const EString& item : i18n->missing())
    {
        if (item == missingKey)
        {
            foundMissing = true;
            break;
        }
    }
    CHECK(foundMissing);

    // 同 en 不同 zh：首条生效，计数不变
    const char* conflict =
        "{\"plugin\":\"TestI18n2\",\"language\":\"zh\",\"entries\":["
        "{\"en\":\"UnitTest Open\",\"where\":\"conflict\",\"zh\":\"打开2\"}]}";
    i18n->registerTable("TestI18n2", "zh", makeJsonResource(conflict));
    CHECK(i18n->translate("UnitTest Open") == "打开");
    CHECK(i18n->entryCount() == before + 2);

    // 非法输入：不崩溃、不改变计数
    i18n->registerTable("TestI18nBad", "zh", EResource());
    i18n->registerTable("TestI18nBad", "zh", makeJsonResource("{not json"));
    CHECK(i18n->entryCount() == before + 2);

    // 恢复默认语言，避免影响同进程后续用例(如插件注册)
    i18n->setLanguage("en");
    CHECK(i18n->getLanguage() == "en");
    CHECK(i18n->translate("UnitTest Open") == "UnitTest Open");
}
