#ifndef REFLECTION_CONFIG_H
#define REFLECTION_CONFIG_H

#include <string>
#include <vector>

/**ExeReflection JSON 配置（由 CMake ee_add_reflection 生成）。*/
class ReflectionConfig
{
public:
    int schemaVersion = 0;
    std::vector<std::string> headers;
    std::vector<std::string> indexRoots;
    std::string outputDir;
    std::string pluginName;
    std::vector<std::string> warnings;

    /**读取并校验 JSON；失败时 error 带字段/文件信息。*/
    bool loadFromFile(const std::string& configPath, std::string& error);

    /**按 ';' 拼接，供现有 ClangFunction 命令行参数使用。*/
    std::string joinHeaders(char separator = ';') const;
    std::string joinIndexRoots(char separator = ';') const;

    /**头文件名去扩展名，作为默认类名（EItemDemo.h -> EItemDemo）。*/
    static std::string classNameFromHeader(const std::string& headerPath);
};

#endif // REFLECTION_CONFIG_H
