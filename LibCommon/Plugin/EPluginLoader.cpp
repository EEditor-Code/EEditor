// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "EPluginLoader.h"
#include <ECommonDefines.h>
#include <FileInfo/EFileInfo.h>

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

#ifdef _WIN32
#include <Windows.h>
#else
#include <dlfcn.h>
#endif

#ifdef _WIN32
/**UTF-8 → 系统 ANSI(ACP)。EPluginLoader 仍使用 A 系列 API,
 *  先做兼容转换; 后续应统一改为 W 系列。*/
std::string EPluginLoader_utf8ToAnsi(const std::string& value)
{
    if (value.empty())
    {
        return std::string();
    }
    const int wideLen = MultiByteToWideChar(CP_UTF8, 0, value.data(),
                                            static_cast<int>(value.size()), nullptr, 0);
    if (wideLen <= 0)
    {
        return std::string();
    }
    std::wstring wide(static_cast<size_t>(wideLen), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value.data(), static_cast<int>(value.size()),
                        &wide[0], wideLen);

    const int ansiLen = WideCharToMultiByte(CP_ACP, 0, wide.data(), wideLen,
                                            nullptr, 0, nullptr, nullptr);
    if (ansiLen <= 0)
    {
        return std::string();
    }
    std::string ansi(static_cast<size_t>(ansiLen), '\0');
    WideCharToMultiByte(CP_ACP, 0, wide.data(), wideLen, &ansi[0], ansiLen,
                        nullptr, nullptr);
    return ansi;
}

/**UTF-8 → 宽字符。*/
std::wstring EPluginLoader_utf8ToWide(const std::string& value)
{
    if (value.empty())
    {
        return std::wstring();
    }
    const int size = MultiByteToWideChar(CP_UTF8, 0, value.data(),
                                         static_cast<int>(value.size()), nullptr, 0);
    if (size <= 0)
    {
        return std::wstring();
    }
    std::wstring out(static_cast<size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value.data(), static_cast<int>(value.size()),
                        &out[0], size);
    return out;
}

/**输出 LoadLibrary 失败的系统错误描述。*/
void EPluginLoader_logLoadError(const char* libFileName, DWORD errorCode)
{
    char* message = nullptr;
    const DWORD flags = FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
                        FORMAT_MESSAGE_IGNORE_INSERTS;
    const DWORD length = FormatMessageA(flags, nullptr, errorCode,
                                        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                                        reinterpret_cast<LPSTR>(&message), 0, nullptr);

    std::string detail;
    if (length > 0 && message != nullptr)
    {
        detail.assign(message, length);
        while (!detail.empty() &&
               (detail.back() == '\r' || detail.back() == '\n' || detail.back() == ' '))
        {
            detail.pop_back();
        }
    }
    if (message != nullptr)
    {
        LocalFree(message);
    }

    ELOG_ERROR("Load library %s failed, error=%lu%s%s", libFileName,
               static_cast<unsigned long>(errorCode),
               detail.empty() ? "" : ", ", detail.c_str());
}

std::string EPluginLoader_getPluginPath(const std::string& exeDir, const std::string& pluginName)
{
    std::string pathPlugin = exeDir + "\\" + pluginName + "\\" + pluginName
#ifdef _DEBUG
            + "d"
#endif
            + ".dll";
    return pathPlugin;
}

bool EPluginLoader_loadLibrary(const char* libFileName, EPlugin::HandleDll& outHandle, EPlugin::Fun_Address& outFun)
{
    outHandle = nullptr;
    outFun = nullptr;

    // Debug/Release 的库文件名后缀不同, 由调用方按配置拼好路径。
    // LOAD_WITH_ALTERED_SEARCH_PATH: 优先在 DLL 自身目录查找依赖,
    // 插件库与其私有依赖同目录存放时必需。
    outHandle = LoadLibraryExA(libFileName, nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (outHandle == nullptr)
    {
        EPluginLoader_logLoadError(libFileName, GetLastError());
        return false;
    }

    outFun = reinterpret_cast<EPlugin::Fun_Address>(
        GetProcAddress(static_cast<HMODULE>(outHandle), "EPluginExportFunction"));
    if (outFun == nullptr)
    {
        ELOG_ERROR("Load library %s failed: export function \"EPluginExportFunction\" not found",
                   libFileName);
        FreeLibrary(static_cast<HMODULE>(outHandle));
        outHandle = nullptr;
        return false;
    }

    ELOG_INFO("Load library %s successfully", libFileName);
    return true;
}

namespace
{
/**读取进程环境变量(宽字符; 动态长度)*/
std::wstring EPluginLoader_getEnvW(const wchar_t* name)
{
    const DWORD n = GetEnvironmentVariableW(name, nullptr, 0);
    if (n == 0)
    {
        return std::wstring();
    }

    std::wstring value(static_cast<size_t>(n), L'\0');
    const DWORD written = GetEnvironmentVariableW(name, &value[0], n);
    if (written == 0 || written >= n)
    {
        return std::wstring();
    }

    value.resize(static_cast<size_t>(written));
    return value;
}

/**ANS(A 枚举拿到的目录名) -> 宽字符(插件目录名为 ASCII, ACP 转换即可)*/
std::wstring EPluginLoader_toWide(const std::string& value)
{
    if (value.empty())
    {
        return std::wstring();
    }

    const int size = MultiByteToWideChar(CP_ACP, 0, value.c_str(),
                                         static_cast<int>(value.size()), nullptr, 0);
    if (size <= 0)
    {
        return std::wstring();
    }

    std::wstring out(static_cast<size_t>(size), L'\0');
    MultiByteToWideChar(CP_ACP, 0, value.c_str(),
                        static_cast<int>(value.size()), &out[0], size);
    return out;
}

/**宽字符 -> UTF-8(仅用于日志, 让日志库按 %s 打印)*/
std::string EPluginLoader_wideToUtf8(const std::wstring& value)
{
    if (value.empty())
    {
        return std::string();
    }

    const int size = WideCharToMultiByte(CP_UTF8, 0, value.c_str(),
                                         static_cast<int>(value.size()), nullptr, 0,
                                         nullptr, nullptr);
    if (size <= 0)
    {
        return std::string();
    }

    std::string out(static_cast<size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, value.c_str(),
                        static_cast<int>(value.size()), &out[0], size,
                        nullptr, nullptr);
    return out;
}

/**PATH 单项归一化: 去首尾空格、外层引号、尾部分隔符(便于比较)*/
std::wstring EPluginLoader_normalizePathEntry(const std::wstring& entry)
{
    size_t begin = 0;
    size_t end = entry.size();
    while (begin < end && (entry[begin] == L' ' || entry[begin] == L'\t'))
    {
        ++begin;
    }
    while (end > begin && (entry[end - 1] == L' ' || entry[end - 1] == L'\t'))
    {
        --end;
    }

    std::wstring value = entry.substr(begin, end - begin);
    if (value.size() >= 2 && value.front() == L'"' && value.back() == L'"')
    {
        value = value.substr(1, value.size() - 2);
    }
    while (!value.empty() && (value.back() == L'\\' || value.back() == L'/'))
    {
        value.pop_back();
    }
    return value;
}

/**PATH 中是否已包含该目录(不区分大小写)*/
bool EPluginLoader_pathHasDir(const std::wstring& pathValue, const std::wstring& dir)
{
    const std::wstring target = EPluginLoader_normalizePathEntry(dir);
    if (target.empty())
    {
        return false;
    }

    size_t start = 0;
    while (start <= pathValue.size())
    {
        size_t end = pathValue.find(L';', start);
        if (end == std::wstring::npos)
        {
            end = pathValue.size();
        }

        const std::wstring entry =
            EPluginLoader_normalizePathEntry(pathValue.substr(start, end - start));
        if (!entry.empty() && _wcsicmp(entry.c_str(), target.c_str()) == 0)
        {
            return true;
        }

        if (end == pathValue.size())
        {
            break;
        }
        start = end + 1;
    }
    return false;
}

/**把尚未存在的插件目录前置到进程 PATH。
 *  运行期 SetEnvironmentVariableW 对后续 LoadLibraryEx 的依赖解析生效(已实测);
 *  已由 VS 调试环境/pyRun/pytest 注入过的目录会被跳过。*/
void EPluginLoader_prependPluginDirsToPath(const std::vector<std::wstring>& dirs)
{
    const std::wstring oldPath = EPluginLoader_getEnvW(L"PATH");

    std::wstring prefix;
    size_t added = 0;
    for (const auto& dir : dirs)
    {
        if (dir.empty() ||
            EPluginLoader_pathHasDir(oldPath, dir) ||
            EPluginLoader_pathHasDir(prefix, dir))
        {
            continue;
        }

        prefix += dir;
        prefix += L';';
        ++added;
        ELOG_DEBUG("EPluginLoader: add plugin dir to PATH: %s",
                   EPluginLoader_wideToUtf8(dir).c_str());
    }

    if (added == 0)
    {
        ELOG_INFO("EPluginLoader: plugin dirs already present in PATH (count=%zu)", dirs.size());
        return;
    }

    std::wstring newPath = prefix + oldPath;
    while (!newPath.empty() && newPath.back() == L';')
    {
        newPath.pop_back();
    }

    if (SetEnvironmentVariableW(L"PATH", newPath.c_str()))
    {
        ELOG_INFO("EPluginLoader: prepended %zu plugin dir(s) to PATH (oldLen=%zu newLen=%zu)",
                  added, oldPath.size(), newPath.size());
    }
    else
    {
        ELOG_ERROR("EPluginLoader: SetEnvironmentVariableW(PATH) failed, error=%lu",
                   static_cast<unsigned long>(GetLastError()));
    }
}
}

#else
std::string EPluginLoader_getPluginPath(const std::string& exeDir, const std::string& pluginName)
{
    std::string pathPlugin = exeDir + "/" + pluginName + "/lib" + pluginName
#ifdef _DEBUG
            + "d"
#endif
            + ".so";
    return pathPlugin;
}

bool EPluginLoader_loadLibrary(const char* libFileName, EPlugin::HandleDll& outHandle, EPlugin::Fun_Address& outFun)
{
    outHandle = nullptr;
    outFun = nullptr;

    outHandle = dlopen(libFileName, RTLD_LAZY);
    if (outHandle == nullptr)
    {
        const char* error = dlerror();
        ELOG_ERROR("Load library %s failed: %s", libFileName,
                   error != nullptr ? error : "unknown error");
        return false;
    }

    // 先清空可能残留的错误状态, 再用 dlerror 判断 dlsym 是否失败。
    dlerror();
    outFun = reinterpret_cast<EPlugin::Fun_Address>(
        dlsym(outHandle, "EPluginExportFunction"));
    if (outFun == nullptr)
    {
        const char* error = dlerror();
        ELOG_ERROR("Load library %s failed: %s", libFileName,
                   error != nullptr ? error : "export symbol not found");
        dlclose(outHandle);
        outHandle = nullptr;
        return false;
    }

    ELOG_INFO("Load library %s successfully", libFileName);
    return true;
}

#endif

struct EPluginLoaderData
{
};

EPluginLoader* EPluginLoader::m_instance = nullptr;

EPluginLoader::EPluginLoader()
{
    m_data = new EPluginLoaderData;
}

EPluginLoader::~EPluginLoader()
{
    delete m_data;
}

EPluginLoader* EPluginLoader::instance()
{
    if (m_instance == nullptr)
    {
        m_instance = new EPluginLoader();
    }
    return m_instance;
}

void EPluginLoader::loadPluginLibraries()
{
#ifdef _WIN32

    const std::string exeDirUtf8 = EFileInfo::getExeDirFullName();
    const std::string exeDir = EPluginLoader_utf8ToAnsi(exeDirUtf8);
    if (exeDir.empty())
    {
        ELOG_ERROR("EPluginLoader: cannot resolve exe directory (utf8=\"%s\")",
                   exeDirUtf8.c_str());
        return;
    }
    SetDllDirectoryA(exeDir.c_str());
    ELOG_DEBUG("SetDllDirectory: %s", exeDir.c_str());

    // 枚举 exe 下的子目录: 每个插件独占一个目录, 目录内为 <PluginName>d.dll
    // (Debug)或 <PluginName>.dll (Release)。
    const std::string searchPath = exeDir + "\\*";
    WIN32_FIND_DATAA findData;
    const HANDLE hFind = FindFirstFileA(searchPath.c_str(), &findData);

    // 先收集全部插件目录, 补齐 PATH 后再加载: FindFirstFile 的顺序不保证,
    // 依赖方插件(如 Plugin3DXmlVsg)可能先于提供方(Plugin3DVsg)被处理。
    std::vector<std::string> pluginDirNames;
    if (hFind != INVALID_HANDLE_VALUE)
    {
        do
        {
            if ((findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0)
            {
                continue;
            }

            const std::string dirName = findData.cFileName;
            if (dirName == "." || dirName == "..")
            {
                continue;
            }

#ifdef _DEBUG
            const std::string dllName = dirName + "d.dll";
#else
            const std::string dllName = dirName + ".dll";
#endif
            const std::string dllPath = exeDir + "\\" + dirName + "\\" + dllName;
            if (GetFileAttributesA(dllPath.c_str()) != INVALID_FILE_ATTRIBUTES)
            {
                ELOG_DEBUG("Found plugin folder: %s", dirName.c_str());
                pluginDirNames.push_back(dirName);
            }
        } while (FindNextFileA(hFind, &findData) != 0);
        FindClose(hFind);
    }

    // 插件私有依赖(如 Plugin3DVsg/Lib3DVsg.dll)按插件目录存放。先把这些目录
    // 前置到进程 PATH, 再 LoadLibrary, 使双击/安装版启动的进程也能解析到它们。
    // VS 调试 / pyRun / pytest 已经注入过同样的目录时, 这里会自动去重。
    if (!pluginDirNames.empty())
    {
        const std::wstring exeDirW = EPluginLoader_utf8ToWide(exeDirUtf8);
        if (exeDirW.empty())
        {
            ELOG_ERROR("EPluginLoader: get exe dir (wide) failed; plugin dirs not added to PATH");
        }
        else
        {
            std::vector<std::wstring> pluginDirPaths;
            pluginDirPaths.reserve(pluginDirNames.size());
            for (const auto& dirName : pluginDirNames)
            {
                pluginDirPaths.push_back(exeDirW + L"\\" + EPluginLoader_toWide(dirName));
            }
            std::sort(pluginDirPaths.begin(), pluginDirPaths.end());
            EPluginLoader_prependPluginDirsToPath(pluginDirPaths);
        }
    }

    for (const auto& dirName : pluginDirNames)
    {
        loadPlugin(dirName.c_str());
    }
#else
    // TODO: Linux/macOS 插件目录扫描
#endif
}

void EPluginLoader::registPlugin()
{
    for (const EPluginPtr& plugin : m_pluginList)
    {
        plugin->registThis();
    }
    for (const EPluginPtr& plugin : m_pluginList)
    {
        plugin->beforeInitThis();
    }
    for (const EPluginPtr& plugin : m_pluginList)
    {
        plugin->initThis();
    }
    for (const EPluginPtr& plugin : m_pluginList)
    {
        plugin->afterInitThis();
    }
}

void EPluginLoader::loadPlugin(const char* pluginName)
{
    if (pluginName == nullptr)
    {
        return;
    }

    const std::string exeDirUtf8 = EFileInfo::getExeDirFullName();
#ifdef _WIN32
    const std::string exeDir = EPluginLoader_utf8ToAnsi(exeDirUtf8);
#else
    const std::string exeDir = exeDirUtf8;
#endif
    if (exeDir.empty())
    {
        ELOG_ERROR("EPluginLoader: cannot resolve exe directory, plugin \"%s\" not loaded",
                   pluginName);
        return;
    }

    const std::string pathPlugin = EPluginLoader_getPluginPath(exeDir, pluginName);

    EPlugin::HandleDll handle = nullptr;
    EPlugin::Fun_Address fun = nullptr;
    if (!loadLibrary(pathPlugin.c_str(), handle, fun))
    {
        return;
    }

    const auto funExport = reinterpret_cast<EPlugin::Fun_EPluginExportFunction>(fun);
    EPluginPtr plugin = funExport();
    if (plugin == nullptr)
    {
        ELOG_ERROR("Load library %s failed: export function returned null", pathPlugin.c_str());
#ifdef _WIN32
        FreeLibrary(static_cast<HMODULE>(handle));
#else
        dlclose(handle);
#endif
        return;
    }

    plugin->setDllHandle(handle);
    plugin->setFunEPluginExportFunction(fun);
    m_pluginList.push_back(plugin);
}

void EPluginLoader::loadPlugin(EPluginPtr plugin)
{
    if (plugin == nullptr)
    {
        return;
    }
    // 仅登记对象；生命周期回调统一由 registPlugin() 驱动，避免 registThis 被调用两次。
    m_pluginList.push_back(plugin);
}

bool EPluginLoader::loadLibrary(const char* libFileName, EPlugin::HandleDll& outHandle, EPlugin::Fun_Address& outFun)
{
    return EPluginLoader_loadLibrary(libFileName, outHandle, outFun);
}

size_t EPluginLoader::getPluginSize()
{
    return m_pluginList.size();
}

EPluginPtr EPluginLoader::getPlugin(size_t index)
{
    if (index < m_pluginList.size())
    {
        return m_pluginList[index];
    }
    return nullptr;
}
