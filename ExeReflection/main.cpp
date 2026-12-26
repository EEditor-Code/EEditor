#include <ECommonDefines.h>
#include <FileInfo/EFileInfo.h>

#include <AutogenCodeGenerator.h>
#include "ReflectionCache.h"
#include "ReflectionConfig.h"
#include "TreeSitterParser.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

bool generateHeaderWithTreeSitter(const std::string& header,
                                  const ReflectionConfig& config,
                                  const EString& outPutDir)
{
    const std::string classNameFilter =
        ReflectionConfig::classNameFromHeader(header);

    tsref::Result result = tsref::collectFile(
        header, config.indexRoots, classNameFilter);

    for (const std::string& warning : result.warnings)
    {
        ELOG_WARN("TreeSitter: %s", warning.c_str());
    }
    for (const std::string& error : result.errors)
    {
        ELOG_ERROR("TreeSitter: %s", error.c_str());
    }
    if (!result.errors.empty())
    {
        return false;
    }

    if (!result.collection || result.collection->needClassNameList.empty())
    {
        ELOG_ERROR("TreeSitter: no target class in %s", header.c_str());
        return false;
    }

    if (!classNameFilter.empty())
    {
        const std::string suffix = "::" + classNameFilter;
        bool found = false;
        for (const auto& kv : result.collection->mapClassPtr)
        {
            if (kv.first == classNameFilter
                || (kv.first.size() > suffix.size()
                    && kv.first.compare(kv.first.size() - suffix.size(),
                                        suffix.size(), suffix) == 0))
            {
                found = true;
                break;
            }
        }
        if (!found)
        {
            ELOG_ERROR("TreeSitter: class \"%s\" not found in %s",
                       classNameFilter.c_str(), header.c_str());
            return false;
        }
    }

    AutogenCodeGeneratorPtr codeGenPtr(new AutogenCodeGenerator);
    codeGenPtr->collectionToFiles(result.collection, outPutDir);
    return true;
}

bool autogenOutputsExist(const std::string& header, const EString& outPutDir)
{
    const std::string stem = ReflectionConfig::classNameFromHeader(header);
    const std::filesystem::path base =
        std::filesystem::u8path(outPutDir) / std::filesystem::u8path(stem);

    const auto exists = [](const std::filesystem::path& path)
    {
        std::error_code ec;
        return std::filesystem::is_regular_file(path, ec);
    };

    std::filesystem::path h = base;
    h += "_autogen.h";
    std::filesystem::path hpp = base;
    hpp += "_autogen.hpp";
    std::filesystem::path plugin = base;
    plugin += "_plugin_autogen.hpp";
    return exists(h) && exists(hpp) && exists(plugin);
}

bool generatePluginAutogen(const ReflectionConfig& config,
                           const EString& outPutDir,
                           std::string& error)
{
    EString content;
    content += "#include <ECommonDefines.h>\n";
    content += "#include <Node/ENode.h>\n";
    content += "#if EE_HAS_INCLUDE(<Document/EManager.h>)\n";
    content += "#include <Document/EManager.h>\n";
    content += "#endif\n\n";

    for (const EString& header : config.headers)
    {
        const std::string stem = ReflectionConfig::classNameFromHeader(header);
        const EString classPluginHeader =
            outPutDir + "/" + stem + "_plugin_autogen.hpp";

        std::error_code ec;
        if (!std::filesystem::is_regular_file(
                std::filesystem::u8path(classPluginHeader), ec))
        {
            error = "class plugin autogen missing: " + classPluginHeader;
            return false;
        }

        content += EString("#include <") + stem + "_plugin_autogen.hpp>\n";
    }
    content += "\n";

    const char* strData1 = R"(
void #PLUGIN_NAME#_registNode_autogen()
{
    ENodePtr typeRoot = new ENode();
    typeRoot->setName("#PLUGIN_NAME#");

    #NODE_REGIST_CALL#

#if EE_HAS_INCLUDE(<Document/EManager.h>)
    EManager::instance()->addToNodeTypeRoot(typeRoot);
#else
    (void)typeRoot;
#endif
}
    )";

    const char* strData2 = R"(
    #NODE_NAME#_registToPlugin(typeRoot);
    )";

    EString temp1 = strData1;
    temp1 = EStringUtil::replace(temp1, "#PLUGIN_NAME#", config.pluginName.data());

    EString temp2;
    for (const EString& header : config.headers)
    {
        EString temp3 = strData2;
        temp3 = EStringUtil::replace(
            temp3, "#NODE_NAME#",
            ReflectionConfig::classNameFromHeader(header).data());
        temp2 += temp3;
    }

    temp1 = EStringUtil::replace(temp1, "#NODE_REGIST_CALL#", temp2.data());
    content += temp1;

    const EString fileName = outPutDir + "/" + config.pluginName + "_autogen.hpp";
    std::ofstream out(std::filesystem::u8path(fileName),
                      std::ios::binary | std::ios::trunc);
    if (!out)
    {
        error = "cannot write: " + fileName;
        return false;
    }
    out << content;
    if (!out)
    {
        error = "write failed: " + fileName;
        return false;
    }
    return true;
}

EString convertFileNameNormalToFileNameAutogen_h(const EString& fileName, const EString& outDir)
{
    EFileInfoPtr fileInfo2 = new EFileInfo(fileName);
    EString baseName = fileInfo2->getBaseName();

    EString fileNameAutogen = outDir + "/" + baseName.substr(0, baseName.size() - 2) + "_autogen.h";
    return fileNameAutogen;
}

EString convertFileNameNormalToFileNameAutogen_hpp(const EString& fileName, const EString& outDir)
{
    EFileInfoPtr fileInfo2 = new EFileInfo(fileName);
    EString baseName = fileInfo2->getBaseName();

    EString fileNameAutogen = outDir + "/" + baseName.substr(0, baseName.size() - 2) + "_autogen.hpp";
    return fileNameAutogen;
}

EString convertFileNameNormalToFileNameAutogen_plugin_hpp(const EString& fileName, const EString& outDir)
{
    EFileInfoPtr fileInfo2 = new EFileInfo(fileName);
    EString baseName = fileInfo2->getBaseName();

    EString fileNameAutogen = outDir + "/" + baseName.substr(0, baseName.size() - 2) + "_plugin_autogen.hpp";
    return fileNameAutogen;
}

namespace
{

void printUsage(const char* exeName)
{
    std::cout
        << "Usage: " << exeName << " --config <reflection.json>\n"
        << "  --config <file>  JSON config generated by ee_add_reflection()\n"
        << "  -h, --help       show this help\n";
}

bool parseArgs(int argc, char* argv[], EString& configFile, bool& helpRequested)
{
    for (int i = 1; i < argc; ++i)
    {
        EString arg = argv[i];
        EString inlineValue;
        bool hasInlineValue = false;

        if (arg.rfind("--", 0) == 0)
        {
            const size_t pos = arg.find('=');
            if (pos != EString::npos)
            {
                inlineValue = arg.substr(pos + 1);
                arg = arg.substr(0, pos);
                hasInlineValue = true;
            }
        }

        if (arg == "--config")
        {
            if (hasInlineValue)
            {
                configFile = inlineValue;
            }
            else
            {
                if (i + 1 >= argc)
                {
                    std::cerr << "Missing value for --config\n";
                    return false;
                }
                configFile = argv[++i];
            }
        }
        else if (arg == "-h" || arg == "--help")
        {
            helpRequested = true;
            return true;
        }
        else
        {
            std::cerr << "Unknown option: " << arg << "\n";
            return false;
        }
    }

    if (configFile.empty())
    {
        std::cerr << "--config is required\n";
        return false;
    }
    return true;
}

} // namespace

int main(int argc, char* argv[])
{
    // 1. 解析命令行：仅支持 --config <json> 与 --help
    EString configFile;
    bool helpRequested = false;
    if (!parseArgs(argc, argv, configFile, helpRequested))
    {
        printUsage(argv[0]);
        return 1;
    }
    if (helpRequested)
    {
        printUsage(argv[0]);
        return 0;
    }

    // 2. 读取并校验 JSON 配置（字段类型/路径/schemaVersion）
    ReflectionConfig config;
    std::string error;
    if (!config.loadFromFile(configFile, error))
    {
        std::cerr << "ReflectionConfig: " << error << "\n";
        return 2;
    }

    // 3. 输出配置阶段的可恢复警告（如索引根不存在）
    for (const std::string& warning : config.warnings)
    {
        ELOG_WARN("ReflectionConfig: %s", warning.c_str());
    }

    // 4. 展开配置字段：输出目录、插件名、头文件列表
    EString outPutDir = config.outputDir;
    EString pluginName = config.pluginName;

    ELOG_INFO("ReflectionConfig: headers=%zu indexRoots=%zu outPutDir=\"%s\" pluginName=\"%s\"",
              config.headers.size(),
              config.indexRoots.size(),
              outPutDir.c_str(),
              pluginName.c_str());

    // 5. 确保输出目录存在
    std::error_code ec;
    std::filesystem::create_directories(
        std::filesystem::u8path(outPutDir), ec);
    if (ec)
    {
        std::cerr << "ReflectionConfig: cannot create outputDir: "
                  << outPutDir << "\n";
        return 4;
    }

    // 6. 展开头文件列表与预期输出文件列表
    EStringList fileNameList = config.headers;
    EStringList fileNameListAutogen;

    for (size_t i = 0; i < fileNameList.size(); ++i)
    {
        fileNameListAutogen.push_back(convertFileNameNormalToFileNameAutogen_h(fileNameList[i], outPutDir));
        fileNameListAutogen.push_back(convertFileNameNormalToFileNameAutogen_hpp(fileNameList[i], outPutDir));
        fileNameListAutogen.push_back(convertFileNameNormalToFileNameAutogen_plugin_hpp(fileNameList[i], outPutDir));
    }

    // 7/8. 读取内容哈希缓存，过滤需要重新生成的头文件
    const EString cacheFile = outPutDir + "/ExeReflection_cache.json";
    ReflectionCache cache;
    std::vector<std::string> cacheWarnings;
    cache.load(cacheFile, cacheWarnings);
    for (const std::string& warning : cacheWarnings)
    {
        ELOG_WARN("ReflectionCache: %s", warning.c_str());
    }

    EStringList fileNameListFiltrated;
    std::map<EString, EString> headerHashes;
    size_t skippedCount = 0;
    for (size_t i = 0; i < fileNameList.size(); ++i)
    {
        const EString& header = fileNameList[i];
        std::string hash;
        std::string hashError;
        if (hashFileContent(header, hash, hashError))
        {
            headerHashes[header] = hash;
        }
        else
        {
            ELOG_WARN("ReflectionCache: %s", hashError.c_str());
        }

        if (!hash.empty()
            && cache.getHash(header) == hash
            && autogenOutputsExist(header, outPutDir))
        {
            ++skippedCount;
            continue;
        }
        fileNameListFiltrated.push_back(header);
    }

    ELOG_INFO("ReflectionCache: %zu skipped, %zu to generate (cache: %s, entries: %zu)",
              skippedCount,
              fileNameListFiltrated.size(),
              cacheFile.c_str(),
              cache.size());

    // 9. 逐个头文件用 tree-sitter 生成 CppInfo → autogen
    bool allOk = true;
    for (size_t i = 0; i < fileNameListFiltrated.size(); ++i)
    {
        const EString& header = fileNameListFiltrated[i];
        if (generateHeaderWithTreeSitter(header, config, outPutDir))
        {
            const auto it = headerHashes.find(header);
            if (it != headerHashes.end())
            {
                cache.setHash(header, it->second);
            }
        }
        else
        {
            cache.setHash(header, std::string());
            allOk = false;
        }
    }

    if (!allOk)
    {
        cache.prune(fileNameList);
        std::string cacheError;
        if (!cache.save(cacheFile, cacheError))
        {
            ELOG_WARN("ReflectionCache: %s", cacheError.c_str());
        }
        std::cerr << "Reflection generation failed\n";
        return 3;
    }

    // 10. 生成插件级 autogen（<pluginName>_autogen.hpp）
    const std::string pluginHash = ReflectionCache::computePluginHash(
        config.pluginName, config.headers, headerHashes);
    const EString pluginFile = outPutDir + "/" + pluginName + "_autogen.hpp";

    std::error_code pluginFileEc;
    const bool pluginFileExists = std::filesystem::is_regular_file(
        std::filesystem::u8path(pluginFile), pluginFileEc);

    if (cache.getPluginHash() != pluginHash || !pluginFileExists)
    {
        std::string pluginError;
        if (!generatePluginAutogen(config, outPutDir, pluginError))
        {
            ELOG_ERROR("PluginAutogen: %s", pluginError.c_str());
            cache.prune(fileNameList);
            std::string cacheError;
            if (!cache.save(cacheFile, cacheError))
            {
                ELOG_WARN("ReflectionCache: %s", cacheError.c_str());
            }
            return 3;
        }
        cache.setPluginHash(pluginHash);
        ELOG_INFO("PluginAutogen: generated %s", pluginFile.c_str());
    }
    else
    {
        ELOG_INFO("PluginAutogen: skipped (cache hit)");
    }
    fileNameListAutogen.push_back(pluginFile);

    cache.prune(fileNameList);
    std::string cacheError;
    if (!cache.save(cacheFile, cacheError))
    {
        ELOG_WARN("ReflectionCache: %s", cacheError.c_str());
    }

#if 0
    // 11. 检查预期输出文件是否存在
    ELOG_INFO("Autogen result checking...");
    for (size_t i = 0; i < fileNameListAutogen.size(); ++i)
    {
        ELOG_INFO("fileName=%s", fileNameListAutogen[i].data());
        EFileInfoPtr fileInfo = new EFileInfo(fileNameListAutogen[i]);
        ELOG_INFO("%s", fileInfo->exist() ? "exist" : "not exist");
    }
#endif

    return 0;
}
