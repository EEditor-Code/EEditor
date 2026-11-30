#include "ReflectionConfig.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <system_error>

namespace fs = std::filesystem;

namespace
{

bool readTextFile(const std::string& path, std::string& out, std::string& error)
{
    std::ifstream in(fs::u8path(path), std::ios::binary);
    if (!in)
    {
        error = "cannot open config file: " + path;
        return false;
    }

    std::ostringstream buffer;
    buffer << in.rdbuf();
    out = buffer.str();

    // 去掉 UTF-8 BOM
    if (out.size() >= 3
        && static_cast<unsigned char>(out[0]) == 0xEF
        && static_cast<unsigned char>(out[1]) == 0xBB
        && static_cast<unsigned char>(out[2]) == 0xBF)
    {
        out.erase(0, 3);
    }
    return true;
}

std::string toUtf8Path(const fs::path& path)
{
    return path.generic_u8string();
}

fs::path resolvePath(const fs::path& baseDir, const std::string& value)
{
    fs::path path = fs::u8path(value);
    if (path.is_relative())
    {
        path = baseDir / path;
    }

    std::error_code ec;
    fs::path normalized = fs::weakly_canonical(path, ec);
    if (ec)
    {
        normalized = path.lexically_normal();
    }
    return normalized;
}

bool getStringArray(const nlohmann::json& json,
                    const char* fieldName,
                    std::vector<std::string>& out,
                    std::string& error)
{
    if (!json.contains(fieldName))
    {
        error = std::string("missing field: ") + fieldName;
        return false;
    }
    const nlohmann::json& value = json.at(fieldName);
    if (!value.is_array())
    {
        error = std::string("field must be an array: ") + fieldName;
        return false;
    }

    out.clear();
    for (const nlohmann::json& item : value)
    {
        if (!item.is_string())
        {
            error = std::string("array item must be a string: ") + fieldName;
            return false;
        }
        out.push_back(item.get<std::string>());
    }
    return true;
}

std::string joinStrings(const std::vector<std::string>& values, char separator)
{
    std::string result;
    for (size_t i = 0; i < values.size(); ++i)
    {
        if (i != 0)
        {
            result += separator;
        }
        result += values[i];
    }
    return result;
}

} // namespace

bool ReflectionConfig::loadFromFile(const std::string& configPath, std::string& error)
{
    schemaVersion = 0;
    headers.clear();
    indexRoots.clear();
    outputDir.clear();
    pluginName.clear();
    warnings.clear();

    std::string content;
    if (!readTextFile(configPath, content, error))
    {
        return false;
    }

    nlohmann::json json;
    try
    {
        json = nlohmann::json::parse(content);
    }
    catch (const std::exception& e)
    {
        error = std::string("JSON parse failed: ") + e.what();
        return false;
    }

    if (!json.is_object())
    {
        error = "config root must be an object";
        return false;
    }

    if (!json.contains("schemaVersion") || !json.at("schemaVersion").is_number_integer())
    {
        error = "schemaVersion must be an integer";
        return false;
    }
    schemaVersion = json.at("schemaVersion").get<int>();
    if (schemaVersion != 1)
    {
        error = "unsupported schemaVersion: " + std::to_string(schemaVersion);
        return false;
    }

    if (!getStringArray(json, "headers", headers, error)
        || !getStringArray(json, "indexRoots", indexRoots, error))
    {
        return false;
    }

    if (!json.contains("outputDir") || !json.at("outputDir").is_string())
    {
        error = "outputDir must be a string";
        return false;
    }
    if (!json.contains("pluginName") || !json.at("pluginName").is_string())
    {
        error = "pluginName must be a string";
        return false;
    }

    outputDir = json.at("outputDir").get<std::string>();
    pluginName = json.at("pluginName").get<std::string>();

    if (outputDir.empty())
    {
        error = "outputDir must not be empty";
        return false;
    }
    if (pluginName.empty())
    {
        error = "pluginName must not be empty";
        return false;
    }

    const fs::path configFile = fs::absolute(fs::u8path(configPath));
    const fs::path baseDir = configFile.parent_path();

    // 头文件：必须存在
    for (std::string& header : headers)
    {
        const fs::path path = resolvePath(baseDir, header);
        std::error_code ec;
        if (!fs::is_regular_file(path, ec))
        {
            error = "header not found: " + toUtf8Path(path);
            return false;
        }
        header = toUtf8Path(path);
    }
    std::sort(headers.begin(), headers.end());
    headers.erase(std::unique(headers.begin(), headers.end()), headers.end());

    // 索引根：不存在时只警告
    std::vector<std::string> validRoots;
    for (const std::string& root : indexRoots)
    {
        const fs::path path = resolvePath(baseDir, root);
        std::error_code ec;
        if (!fs::is_directory(path, ec))
        {
            warnings.push_back("index root not found, skipped: " + toUtf8Path(path));
            continue;
        }
        validRoots.push_back(toUtf8Path(path));
    }
    std::sort(validRoots.begin(), validRoots.end());
    validRoots.erase(std::unique(validRoots.begin(), validRoots.end()), validRoots.end());
    indexRoots.swap(validRoots);

    outputDir = toUtf8Path(resolvePath(baseDir, outputDir));

    return true;
}

std::string ReflectionConfig::joinHeaders(char separator) const
{
    return joinStrings(headers, separator);
}

std::string ReflectionConfig::joinIndexRoots(char separator) const
{
    return joinStrings(indexRoots, separator);
}

std::string ReflectionConfig::classNameFromHeader(const std::string& headerPath)
{
    return fs::u8path(headerPath).stem().u8string();
}
