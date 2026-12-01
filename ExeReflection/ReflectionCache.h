#ifndef REFLECTION_CACHE_H
#define REFLECTION_CACHE_H

#include <map>
#include <string>
#include <vector>

/**ExeReflection 增量缓存：header 路径 → 文件内容哈希。*/
class ReflectionCache
{
public:
    /**读取缓存；文件不存在视为空缓存，JSON 损坏时给出 warning。*/
    void load(const std::string& path, std::vector<std::string>& warnings);

    /**写入缓存（临时文件 + rename 原子替换）。*/
    bool save(const std::string& path, std::string& error) const;

    /**获取某 header 的缓存哈希；不存在返回空串。*/
    std::string getHash(const std::string& header) const;

    /**更新某 header 的哈希。*/
    void setHash(const std::string& header, const std::string& hash);

    /**只保留当前配置中的 header，删除多余条目。*/
    void prune(const std::vector<std::string>& currentHeaders);

    size_t size() const;

    /**插件级 autogen 的输入指纹。*/
    std::string getPluginHash() const;
    void setPluginHash(const std::string& hash);

    /**计算插件级 autogen 指纹：模板版本 + pluginName + header 顺序 + header 哈希。*/
    static std::string computePluginHash(
        const std::string& pluginName,
        const std::vector<std::string>& headers,
        const std::map<std::string, std::string>& headerHashes);

private:
    std::map<std::string, std::string> m_headerHashes;
    std::string m_pluginHash;
};

/**计算文件内容哈希（FNV-1a 64，16 位小写十六进制）。*/
bool hashFileContent(const std::string& path, std::string& hash, std::string& error);

/**计算字符串哈希（FNV-1a 64，16 位小写十六进制）。*/
std::string hashString(const std::string& text);

#endif // REFLECTION_CACHE_H
