#include "test_reflection_cache.h"
#include "test_check.h"

#include <ReflectionCache.h>

#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <system_error>
#include <vector>

namespace
{

namespace fs = std::filesystem;

void writeFile(const fs::path& path, const std::string& content)
{
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out << content;
}

}

void testReflectionCache()
{
    const fs::path root = fs::temp_directory_path() / "ee_reflection_cache_test";
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root);

    // ===== 字符串 / 文件哈希 =====
    CHECK(hashString("abc") == hashString("abc"));
    CHECK(hashString("abc") != hashString("abd"));
    CHECK(hashString("").size() == static_cast<size_t>(16));

    const fs::path hashFile = root / "a.h";
    writeFile(hashFile, "alpha");

    std::string hash1;
    std::string error;
    CHECK(hashFileContent(hashFile.u8string(), hash1, error));
    CHECK(!hash1.empty());

    std::string hash2;
    CHECK(hashFileContent(hashFile.u8string(), hash2, error));
    CHECK(hash1 == hash2);

    writeFile(hashFile, "beta");
    std::string hash3;
    CHECK(hashFileContent(hashFile.u8string(), hash3, error));
    CHECK(hash3 != hash1);

    std::string missingHash;
    CHECK(!hashFileContent((root / "missing.h").u8string(), missingHash, error));
    CHECK(!error.empty());

    // ===== 缓存文件不存在 =====
    const fs::path cachePath = root / "cache.json";
    ReflectionCache cache;
    std::vector<std::string> warnings;
    cache.load(cachePath.u8string(), warnings);
    CHECK(cache.size() == static_cast<size_t>(0));
    CHECK(cache.getPluginHash().empty());
    CHECK(warnings.empty());

    // ===== set/get/prune + save/load =====
    cache.setHash("a.h", "h1");
    cache.setHash("b.h", "h2");
    cache.setHash("c.h", "h3");
    cache.setPluginHash("p1");
    CHECK(cache.getHash("a.h") == "h1");

    cache.prune({"a.h", "c.h"});
    CHECK(cache.size() == static_cast<size_t>(2));
    CHECK(cache.getHash("b.h").empty());

    error.clear();
    CHECK(cache.save(cachePath.u8string(), error));
    CHECK(error.empty());

    ReflectionCache loaded;
    warnings.clear();
    loaded.load(cachePath.u8string(), warnings);
    CHECK(warnings.empty());
    CHECK(loaded.size() == static_cast<size_t>(2));
    CHECK(loaded.getHash("a.h") == "h1");
    CHECK(loaded.getHash("c.h") == "h3");
    CHECK(loaded.getPluginHash() == "p1");

    // ===== 覆盖已有缓存 =====
    loaded.setHash("a.h", "h1b");
    error.clear();
    CHECK(loaded.save(cachePath.u8string(), error));
    CHECK(error.empty());

    ReflectionCache loaded2;
    warnings.clear();
    loaded2.load(cachePath.u8string(), warnings);
    CHECK(loaded2.getHash("a.h") == "h1b");

    // ===== 旧缓存缺少 pluginHash =====
    const fs::path noPluginPath = root / "no_plugin_hash.json";
    writeFile(noPluginPath, "{\"headers\":{\"x\":\"hx\"}}");
    ReflectionCache noPlugin;
    warnings.clear();
    noPlugin.load(noPluginPath.u8string(), warnings);
    CHECK(noPlugin.size() == static_cast<size_t>(1));
    CHECK(noPlugin.getPluginHash().empty());

    // ===== JSON 损坏 =====
    const fs::path badPath = root / "bad.json";
    writeFile(badPath, "{ this is not json");
    ReflectionCache bad;
    warnings.clear();
    bad.load(badPath.u8string(), warnings);
    CHECK(bad.size() == static_cast<size_t>(0));
    CHECK(!warnings.empty());

    // ===== headers 不是对象 =====
    const fs::path badHeadersPath = root / "bad_headers.json";
    writeFile(badHeadersPath, "{\"headers\":[]}");
    ReflectionCache badHeaders;
    warnings.clear();
    badHeaders.load(badHeadersPath.u8string(), warnings);
    CHECK(badHeaders.size() == static_cast<size_t>(0));
    CHECK(!warnings.empty());

    // ===== header 值不是字符串 =====
    const fs::path badValuePath = root / "bad_value.json";
    writeFile(badValuePath, "{\"headers\":{\"x\":1},\"pluginHash\":\"p\"}");
    ReflectionCache badValue;
    warnings.clear();
    badValue.load(badValuePath.u8string(), warnings);
    CHECK(badValue.size() == static_cast<size_t>(0));
    CHECK(!warnings.empty());
    CHECK(badValue.getPluginHash() == "p");

    // ===== 插件哈希 =====
    std::map<std::string, std::string> hashes = {
        {"a.h", "h1"},
        {"b.h", "h2"}
    };
    std::vector<std::string> headers = {"a.h", "b.h"};
    const std::string pluginHash1 =
        ReflectionCache::computePluginHash("PluginA", headers, hashes);
    CHECK(!pluginHash1.empty());
    CHECK(pluginHash1
          == ReflectionCache::computePluginHash("PluginA", headers, hashes));

    CHECK(pluginHash1
          != ReflectionCache::computePluginHash("PluginB", headers, hashes));
    CHECK(pluginHash1
          != ReflectionCache::computePluginHash("PluginA", {"a.h"}, hashes));

    std::map<std::string, std::string> changedHashes = hashes;
    changedHashes["a.h"] = "changed";
    CHECK(pluginHash1
          != ReflectionCache::computePluginHash("PluginA", headers, changedHashes));
    CHECK(pluginHash1
          != ReflectionCache::computePluginHash("PluginA", {"a.h", "b.h", "c.h"}, hashes));

    // ===== UTF-8 路径 =====
    const fs::path unicodePath =
        root / fs::u8path("缓存目录") / fs::u8path("cache.json");
    ReflectionCache unicodeCache;
    unicodeCache.setHash("x", "hx");
    error.clear();
    CHECK(unicodeCache.save(unicodePath.u8string(), error));
    CHECK(error.empty());

    ReflectionCache unicodeLoaded;
    warnings.clear();
    unicodeLoaded.load(unicodePath.u8string(), warnings);
    CHECK(unicodeLoaded.getHash("x") == "hx");

    // ===== UTF-8 BOM =====
    const fs::path bomPath = root / "bom.json";
    writeFile(bomPath, std::string("\xEF\xBB\xBF") + "{\"headers\":{\"x\":\"h\"}}");
    ReflectionCache bom;
    warnings.clear();
    bom.load(bomPath.u8string(), warnings);
    CHECK(bom.getHash("x") == "h");

    fs::remove_all(root, ec);
}
