#include "ReflectionCache.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <set>
#include <sstream>
#include <system_error>

namespace fs = std::filesystem;

namespace
{

bool readTextFile(const std::string& path, std::string& out)
{
    std::ifstream in(fs::u8path(path), std::ios::binary);
    if (!in)
    {
        return false;
    }

    std::ostringstream buffer;
    buffer << in.rdbuf();
    out = buffer.str();

    if (out.size() >= 3
        && static_cast<unsigned char>(out[0]) == 0xEF
        && static_cast<unsigned char>(out[1]) == 0xBB
        && static_cast<unsigned char>(out[2]) == 0xBF)
    {
        out.erase(0, 3);
    }
    return true;
}

std::string toHex64(std::uint64_t value)
{
    std::ostringstream out;
    out << std::hex << std::setw(16) << std::setfill('0') << value;
    return out.str();
}

} // namespace

bool hashFileContent(const std::string& path, std::string& hash, std::string& error)
{
    hash.clear();

    std::ifstream in(fs::u8path(path), std::ios::binary);
    if (!in)
    {
        error = "cannot open: " + path;
        return false;
    }

    std::uint64_t value = 14695981039346656037ULL;
    char buffer[4096];
    while (in.read(buffer, sizeof(buffer)) || in.gcount() > 0)
    {
        const std::streamsize count = in.gcount();
        for (std::streamsize i = 0; i < count; ++i)
        {
            value ^= static_cast<unsigned char>(buffer[i]);
            value *= 1099511628211ULL;
        }
        if (!in)
        {
            break;
        }
    }

    hash = toHex64(value);
    return true;
}

std::string hashString(const std::string& text)
{
    std::uint64_t value = 14695981039346656037ULL;
    for (unsigned char c : text)
    {
        value ^= c;
        value *= 1099511628211ULL;
    }
    return toHex64(value);
}

void ReflectionCache::load(const std::string& path, std::vector<std::string>& warnings)
{
    m_headerHashes.clear();
    m_pluginHash.clear();

    if (!fs::exists(fs::u8path(path)))
    {
        return;
    }

    std::string content;
    if (!readTextFile(path, content))
    {
        warnings.push_back("cannot read reflection cache: " + path);
        return;
    }

    nlohmann::json json;
    try
    {
        json = nlohmann::json::parse(content);
    }
    catch (const std::exception& e)
    {
        warnings.push_back(std::string("reflection cache JSON parse failed: ") + e.what());
        return;
    }

    if (!json.is_object()
        || !json.contains("headers")
        || !json.at("headers").is_object())
    {
        warnings.push_back("reflection cache has no headers object; ignored");
        return;
    }

    for (auto it = json.at("headers").begin(); it != json.at("headers").end(); ++it)
    {
        if (!it.value().is_string())
        {
            warnings.push_back("reflection cache entry is not a string: " + it.key());
            continue;
        }
        m_headerHashes[it.key()] = it.value().get<std::string>();
    }

    if (json.contains("pluginHash") && json.at("pluginHash").is_string())
    {
        m_pluginHash = json.at("pluginHash").get<std::string>();
    }
}

bool ReflectionCache::save(const std::string& path, std::string& error) const
{
    nlohmann::json headers = nlohmann::json::object();
    for (const auto& kv : m_headerHashes)
    {
        headers[kv.first] = kv.second;
    }

    nlohmann::json json;
    json["headers"] = std::move(headers);
    json["pluginHash"] = m_pluginHash;

    std::error_code ec;
    fs::path target = fs::u8path(path);
    if (!target.parent_path().empty())
    {
        fs::create_directories(target.parent_path(), ec);
        if (ec)
        {
            error = "cannot create cache directory: " + target.parent_path().u8string();
            return false;
        }
    }

    fs::path temp = target;
    temp += ".tmp";

    {
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        if (!out)
        {
            error = "cannot write cache temp file: " + temp.u8string();
            return false;
        }
        out << json.dump(2) << "\n";
    }

    fs::rename(temp, target, ec);
    if (ec)
    {
        // Windows 上目标已存在时 rename 可能失败，先删除再重试一次。
        ec.clear();
        fs::remove(target, ec);
        ec.clear();
        fs::rename(temp, target, ec);
        if (ec)
        {
            error = "cannot replace cache file: " + target.u8string();
            fs::remove(temp, ec);
            return false;
        }
    }
    return true;
}

std::string ReflectionCache::getHash(const std::string& header) const
{
    const auto it = m_headerHashes.find(header);
    return it == m_headerHashes.end() ? std::string() : it->second;
}

void ReflectionCache::setHash(const std::string& header, const std::string& hash)
{
    m_headerHashes[header] = hash;
}

void ReflectionCache::prune(const std::vector<std::string>& currentHeaders)
{
    const std::set<std::string> current(currentHeaders.begin(), currentHeaders.end());
    for (auto it = m_headerHashes.begin(); it != m_headerHashes.end();)
    {
        if (current.find(it->first) == current.end())
        {
            it = m_headerHashes.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

size_t ReflectionCache::size() const
{
    return m_headerHashes.size();
}

std::string ReflectionCache::getPluginHash() const
{
    return m_pluginHash;
}

void ReflectionCache::setPluginHash(const std::string& hash)
{
    m_pluginHash = hash;
}

std::string ReflectionCache::computePluginHash(
    const std::string& pluginName,
    const std::vector<std::string>& headers,
    const std::map<std::string, std::string>& headerHashes)
{
    std::string text = "plugin-autogen-v1\n";
    text += pluginName + "\n";
    for (const std::string& header : headers)
    {
        text += header + "\n";
        const auto it = headerHashes.find(header);
        text += (it == headerHashes.end() ? std::string() : it->second) + "\n";
    }
    return hashString(text);
}
