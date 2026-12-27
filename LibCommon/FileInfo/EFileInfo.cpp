// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "EFileInfo.h"
#include <ECommonDefines.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

#if defined(__APPLE__)
#include <mach-o/dyld.h>
#endif

namespace fs = std::filesystem;

namespace
{

#ifdef _WIN32

std::wstring utf8ToWide(const std::string& value)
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

std::string wideToUtf8(const std::wstring& value)
{
    if (value.empty())
    {
        return std::string();
    }
    const int size = WideCharToMultiByte(CP_UTF8, 0, value.data(),
                                         static_cast<int>(value.size()), nullptr, 0,
                                         nullptr, nullptr);
    if (size <= 0)
    {
        return std::string();
    }
    std::string out(static_cast<size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, value.data(), static_cast<int>(value.size()),
                        &out[0], size, nullptr, nullptr);
    return out;
}

std::wstring getEnvW(const wchar_t* name)
{
    const DWORD needed = GetEnvironmentVariableW(name, nullptr, 0);
    if (needed == 0)
    {
        return std::wstring();
    }
    std::wstring value(static_cast<size_t>(needed), L'\0');
    const DWORD written = GetEnvironmentVariableW(name, &value[0], needed);
    if (written == 0 || written >= needed)
    {
        return std::wstring();
    }
    value.resize(static_cast<size_t>(written));
    return value;
}

#endif // _WIN32

std::string toLowerCopy(std::string value)
{
    for (char& c : value)
    {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return value;
}

/**扩展名(不含点); "a.tar.gz" -> "gz", ".gitignore" -> ""。*/
std::string extensionWithoutDot(const fs::path& path)
{
    std::string ext = path.extension().u8string();
    if (!ext.empty() && ext.front() == '.')
    {
        ext.erase(ext.begin());
    }
    return ext;
}

bool extensionMatches(const fs::path& path, const std::string& extension)
{
    std::string wanted = extension;
    if (!wanted.empty() && wanted.front() == '.')
    {
        wanted.erase(wanted.begin());
    }
    if (wanted.empty())
    {
        return true;
    }
    return toLowerCopy(extensionWithoutDot(path)) == toLowerCopy(wanted);
}

#ifdef _WIN32

EString formatLocalTime(int year, int month, int day,
                        int hour, int minute, int second)
{
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d",
                  year, month, day, hour, minute, second);
    return EString(buffer);
}

#endif // _WIN32

EString resolveWritableDataDir()
{
    const EString exeDir = EFileInfo::getExeDirFullName();

#ifdef _WIN32
    // exe 同级可写时沿用 exe 目录(开发树/免安装 zip)
    if (!exeDir.empty())
    {
        const std::wstring probe = utf8ToWide(exeDir + "/.__ee_write_probe.tmp");
        HANDLE h = CreateFileW(probe.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                               FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
        if (h != INVALID_HANDLE_VALUE)
        {
            CloseHandle(h);
            return exeDir;
        }
    }

    const std::wstring appData = getEnvW(L"APPDATA");
    if (!appData.empty())
    {
        const EString dir = EString(wideToUtf8(appData)) + "/EEditor";
        std::error_code ec;
        fs::create_directories(fs::u8path(dir), ec);
        if (!ec)
        {
            ELOG_INFO("getWritableDataDir: exe dir not writable, using %s", dir.c_str());
            return dir;
        }
        ELOG_WARN("getWritableDataDir: cannot create %s", dir.c_str());
    }
    else
    {
        ELOG_ERROR("getWritableDataDir: APPDATA unavailable, falling back to exe dir");
    }
    return exeDir;
#else
    const char* xdg = std::getenv("XDG_DATA_HOME");
    std::string base;
    if (xdg != nullptr && xdg[0] != '\0')
    {
        base = xdg;
    }
    else
    {
        const char* home = std::getenv("HOME");
        if (home != nullptr && home[0] != '\0')
        {
            base = std::string(home) + "/.local/share";
        }
    }

    if (!base.empty())
    {
        const EString dir = EString(base) + "/EEditor";
        std::error_code ec;
        fs::create_directories(fs::u8path(dir), ec);
        if (!ec)
        {
            return dir;
        }
        ELOG_WARN("getWritableDataDir: cannot create %s", dir.c_str());
    }
    return exeDir;
#endif
}

} // namespace

EFileInfo::EFileInfo(const EString& path)
    : m_filePath(path)
{
}

EFileInfo::~EFileInfo() = default;

EFileInfo& EFileInfo::operator=(const EFileInfo& value)
{
    if (this != &value)
    {
        m_filePath = value.m_filePath;
    }
    return *this;
}

EFileInfo::TYPE EFileInfo::getType() const
{
    std::error_code ec;
    const bool isDir = fs::is_directory(fs::u8path(m_filePath), ec);
    return (isDir && !ec) ? DIR : FILE;
}

EString EFileInfo::getFilePath() const
{
    return m_filePath;
}

EString EFileInfo::getDir() const
{
    const fs::path parent = fs::u8path(m_filePath).parent_path();
    return parent.empty() ? EString() : EString(parent.u8string());
}

EString EFileInfo::getExtension() const
{
    return EString(extensionWithoutDot(fs::u8path(m_filePath)));
}

EString EFileInfo::getBaseName() const
{
    return EString(fs::u8path(m_filePath).filename().u8string());
}

EString EFileInfo::getBaseNameWithoutExtension() const
{
    return EString(fs::u8path(m_filePath).stem().u8string());
}

EString EFileInfo::getModifiedTimeStr() const
{
#ifdef _WIN32
    // 不打开文件句柄: 被独占/无读权限的文件也能取时间
    WIN32_FILE_ATTRIBUTE_DATA data;
    const std::wstring path = utf8ToWide(m_filePath);
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data))
    {
        ELOG_ERROR("getModifiedTimeStr: GetFileAttributesExW failed for %s", m_filePath.c_str());
        return EString();
    }

    SYSTEMTIME utc;
    SYSTEMTIME localTime;
    if (!FileTimeToSystemTime(&data.ftLastWriteTime, &utc) ||
        !SystemTimeToTzSpecificLocalTime(nullptr, &utc, &localTime))
    {
        ELOG_ERROR("getModifiedTimeStr: time conversion failed for %s", m_filePath.c_str());
        return EString();
    }
    return formatLocalTime(localTime.wYear, localTime.wMonth, localTime.wDay,
                           localTime.wHour, localTime.wMinute, localTime.wSecond);
#else
    struct stat st;
    if (stat(m_filePath.c_str(), &st) != 0)
    {
        ELOG_ERROR("getModifiedTimeStr: stat failed for %s", m_filePath.c_str());
        return EString();
    }

    struct tm timeInfo;
    if (localtime_r(&st.st_mtime, &timeInfo) == nullptr)
    {
        ELOG_ERROR("getModifiedTimeStr: localtime_r failed for %s", m_filePath.c_str());
        return EString();
    }

    char buffer[32];
    if (std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &timeInfo) == 0)
    {
        return EString();
    }
    return EString(buffer);
#endif
}

EFileInfoPtrList EFileInfo::getFileNameListInDir(const EString& path,
                                                 const EString& extension,
                                                 bool ifRecurve)
{
    EFileInfoPtrList result;

    const fs::path root = fs::u8path(path);
    const fs::directory_options options = fs::directory_options::skip_permission_denied;

    std::vector<std::string> files;
    const auto collect = [&files, &extension](const fs::directory_entry& entry)
    {
        std::error_code fileEc;
        if (entry.is_regular_file(fileEc) && extensionMatches(entry.path(), extension))
        {
            files.push_back(entry.path().u8string());
        }
    };

    std::error_code ec;
    if (ifRecurve)
    {
        for (fs::recursive_directory_iterator it(root, options, ec), end;
             it != end; it.increment(ec))
        {
            if (ec)
            {
                ec.clear();
                continue;
            }
            collect(*it);
        }
    }
    else
    {
        for (fs::directory_iterator it(root, options, ec), end;
             it != end; it.increment(ec))
        {
            if (ec)
            {
                ec.clear();
                continue;
            }
            collect(*it);
        }
    }

    if (ec)
    {
        ELOG_WARN("getFileNameListInDir: enumeration stopped early for %s", path.c_str());
    }

    std::sort(files.begin(), files.end());
    result.reserve(files.size());
    for (const std::string& file : files)
    {
        result.push_back(new EFileInfo(file));
    }
    return result;
}

EString EFileInfo::getExeDirFullName()
{
#ifdef _WIN32
    std::wstring path(MAX_PATH, L'\0');
    for (;;)
    {
        const DWORD n = GetModuleFileNameW(nullptr, &path[0],
                                           static_cast<DWORD>(path.size()));
        if (n == 0)
        {
            ELOG_ERROR("getExeDirFullName: GetModuleFileNameW failed, error=%lu",
                       static_cast<unsigned long>(GetLastError()));
            return EString();
        }
        if (static_cast<size_t>(n) < path.size())
        {
            path.resize(static_cast<size_t>(n));
            break;
        }
        if (path.size() >= 32768)
        {
            ELOG_ERROR("getExeDirFullName: path too long");
            return EString();
        }
        path.resize(path.size() * 2);
    }

    const size_t slash = path.find_last_of(L"\\/");
    if (slash == std::wstring::npos)
    {
        return EString();
    }
    return EString(wideToUtf8(path.substr(0, slash)));
#elif defined(__linux__)
    char buffer[4096];
    const ssize_t len = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
    if (len <= 0)
    {
        ELOG_ERROR("getExeDirFullName: readlink(/proc/self/exe) failed");
        return EString();
    }
    buffer[len] = '\0';
    const std::string path(buffer);
    const size_t slash = path.find_last_of('/');
    return slash == std::string::npos ? EString() : EString(path.substr(0, slash));
#elif defined(__APPLE__)
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::string buffer(static_cast<size_t>(size), '\0');
    if (_NSGetExecutablePath(&buffer[0], &size) != 0)
    {
        ELOG_ERROR("getExeDirFullName: _NSGetExecutablePath failed");
        return EString();
    }
    const fs::path path = fs::u8path(buffer.c_str());
    return EString(path.parent_path().u8string());
#else
    ELOG_WARN("getExeDirFullName: unsupported platform");
    return EString();
#endif
}

EString EFileInfo::getWritableDataDir()
{
    // C++11 魔法静态: 首次调用线程安全
    static const EString s_dir = resolveWritableDataDir();
    return s_dir;
}

bool EFileInfo::exist() const
{
    std::error_code ec;
    const bool found = fs::exists(fs::u8path(m_filePath), ec);
    return found && !ec;
}
