// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "EFileDialog.h"

#ifdef _WIN32
#include <windows.h>
#include <objbase.h>
#include <shobjidl.h>

#include <string>
#include <vector>
#endif

namespace
{

#ifdef _WIN32

std::wstring utf8ToWide(const EString& text)
{
    if (text.empty())
    {
        return std::wstring();
    }
    const int length = MultiByteToWideChar(
        CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()), nullptr, 0);
    if (length <= 0)
    {
        return std::wstring();
    }
    std::wstring result(static_cast<size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(),
                        static_cast<int>(text.size()), &result[0], length);
    return result;
}

EString wideToUtf8(const wchar_t* text)
{
    if (text == nullptr || *text == L'\0')
    {
        return EString();
    }
    const int length = WideCharToMultiByte(
        CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    if (length <= 1)
    {
        return EString();
    }
    EString result(static_cast<size_t>(length - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, &result[0], length - 1,
                        nullptr, nullptr);
    return result;
}

/**COM 初始化守卫：配对 CoInitializeEx / CoUninitialize。*/
struct ComInitGuard
{
    bool initialized = false;
    bool available = false;

    ComInitGuard()
    {
        const HRESULT hr = CoInitializeEx(
            nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        initialized = SUCCEEDED(hr);
        available = SUCCEEDED(hr) || hr == RPC_E_CHANGED_MODE;
    }

    ~ComInitGuard()
    {
        if (initialized)
        {
            CoUninitialize();
        }
    }
};

struct FilterSpec
{
    std::wstring name;
    std::wstring pattern;
};

std::string trimCopy(const std::string& text)
{
    size_t begin = 0;
    while (begin < text.size()
           && (text[begin] == ' ' || text[begin] == '\t'))
    {
        ++begin;
    }
    size_t end = text.size();
    while (end > begin
           && (text[end - 1] == ' ' || text[end - 1] == '\t'))
    {
        --end;
    }
    return text.substr(begin, end - begin);
}

/**将模式串中的空格/分号分隔符统一为 COM 要求的 ';' 分隔。*/
std::string normalizePatterns(const std::string& raw)
{
    std::string result;
    std::string token;
    auto flush = [&]()
    {
        if (!token.empty())
        {
            if (!result.empty())
            {
                result += ';';
            }
            result += token;
            token.clear();
        }
    };
    for (char ch : raw)
    {
        if (ch == ' ' || ch == '\t' || ch == ';')
        {
            flush();
        }
        else
        {
            token += ch;
        }
    }
    flush();
    return result;
}

/**解析过滤器：
 *  Qt 风格 "Description (*.a *.b);;All Files (*.*)"，
 *  或简单模式串 "*.log;*.txt"。*/
std::vector<FilterSpec> parseFilter(const EString& filter)
{
    std::vector<FilterSpec> specs;
    if (filter.empty())
    {
        return specs;
    }

    size_t start = 0;
    while (start <= filter.size())
    {
        const size_t sep = filter.find(";;", start);
        const std::string segment = filter.substr(
            start, sep == std::string::npos ? std::string::npos : sep - start);

        std::string description;
        std::string patterns;
        const size_t open = segment.find('(');
        const size_t close = segment.rfind(')');
        if (open != std::string::npos && close != std::string::npos
            && close > open)
        {
            description = trimCopy(segment.substr(0, open));
            patterns = segment.substr(open + 1, close - open - 1);
        }
        else
        {
            description = "Files";
            patterns = segment;
        }

        const std::string normalized = normalizePatterns(patterns);
        if (!normalized.empty())
        {
            FilterSpec spec;
            spec.name = utf8ToWide(description.empty() ? "Files" : description);
            spec.pattern = utf8ToWide(normalized);
            specs.push_back(spec);
        }

        if (sep == std::string::npos)
        {
            break;
        }
        start = sep + 2;
    }
    return specs;
}

void applyCommonDialogOptions(IFileDialog* dialog, DWORD extraOptions)
{
    DWORD options = 0;
    if (SUCCEEDED(dialog->GetOptions(&options)))
    {
        dialog->SetOptions(options | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST
                           | extraOptions);
    }
}

void applyDialogTitleAndDir(IFileDialog* dialog,
                            const EString& caption,
                            const EString& dir)
{
    if (!caption.empty())
    {
        const std::wstring wideCaption = utf8ToWide(caption);
        dialog->SetTitle(wideCaption.c_str());
    }
    if (!dir.empty())
    {
        const std::wstring wideDir = utf8ToWide(dir);
        IShellItem* folder = nullptr;
        if (SUCCEEDED(SHCreateItemFromParsingName(
                wideDir.c_str(), nullptr, IID_PPV_ARGS(&folder)))
            && folder != nullptr)
        {
            dialog->SetFolder(folder);
            folder->Release();
        }
    }
}

void applyDialogFilter(IFileDialog* dialog, const EString& filter)
{
    const std::vector<FilterSpec> specs = parseFilter(filter);
    if (specs.empty())
    {
        return;
    }
    std::vector<COMDLG_FILTERSPEC> comSpecs;
    comSpecs.reserve(specs.size());
    for (const FilterSpec& spec : specs)
    {
        COMDLG_FILTERSPEC comSpec = {};
        comSpec.pszName = spec.name.c_str();
        comSpec.pszSpec = spec.pattern.c_str();
        comSpecs.push_back(comSpec);
    }
    dialog->SetFileTypes(static_cast<UINT>(comSpecs.size()), comSpecs.data());
    dialog->SetFileTypeIndex(1);
}

EString shellItemPath(IShellItem* item)
{
    if (item == nullptr)
    {
        return EString();
    }
    PWSTR path = nullptr;
    EString result;
    if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))
        && path != nullptr)
    {
        result = wideToUtf8(path);
        CoTaskMemFree(path);
    }
    return result;
}

bool showOpenDialog(bool multiSelect,
                    const EString& caption,
                    const EString& dir,
                    const EString& filter,
                    std::vector<EString>& outPaths)
{
    outPaths.clear();
    ComInitGuard com;
    if (!com.available)
    {
        return false;
    }

    IFileOpenDialog* dialog = nullptr;
    const HRESULT createResult = CoCreateInstance(
        CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(&dialog));
    if (FAILED(createResult) || dialog == nullptr)
    {
        return false;
    }

    applyCommonDialogOptions(dialog,
        FOS_FILEMUSTEXIST | (multiSelect ? FOS_ALLOWMULTISELECT : 0));
    applyDialogTitleAndDir(dialog, caption, dir);
    applyDialogFilter(dialog, filter);

    bool ok = false;
    if (SUCCEEDED(dialog->Show(GetActiveWindow())))
    {
        if (multiSelect)
        {
            IShellItemArray* results = nullptr;
            if (SUCCEEDED(dialog->GetResults(&results)) && results != nullptr)
            {
                DWORD count = 0;
                results->GetCount(&count);
                for (DWORD i = 0; i < count; ++i)
                {
                    IShellItem* item = nullptr;
                    if (SUCCEEDED(results->GetItemAt(i, &item))
                        && item != nullptr)
                    {
                        const EString path = shellItemPath(item);
                        if (!path.empty())
                        {
                            outPaths.push_back(path);
                        }
                        item->Release();
                    }
                }
                results->Release();
                ok = !outPaths.empty();
            }
        }
        else
        {
            IShellItem* item = nullptr;
            if (SUCCEEDED(dialog->GetResult(&item)) && item != nullptr)
            {
                const EString path = shellItemPath(item);
                if (!path.empty())
                {
                    outPaths.push_back(path);
                    ok = true;
                }
                item->Release();
            }
        }
    }

    dialog->Release();
    return ok;
}

EString showSaveDialog(const EString& caption,
                       const EString& dir,
                       const EString& filter,
                       const EString& defaultFileName)
{
    ComInitGuard com;
    if (!com.available)
    {
        return EString();
    }

    IFileSaveDialog* dialog = nullptr;
    const HRESULT createResult = CoCreateInstance(
        CLSID_FileSaveDialog, nullptr, CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(&dialog));
    if (FAILED(createResult) || dialog == nullptr)
    {
        return EString();
    }

    applyCommonDialogOptions(dialog, FOS_OVERWRITEPROMPT);
    applyDialogTitleAndDir(dialog, caption, dir);
    applyDialogFilter(dialog, filter);
    if (!defaultFileName.empty())
    {
        const std::wstring wideName = utf8ToWide(defaultFileName);
        dialog->SetFileName(wideName.c_str());
    }

    EString result;
    if (SUCCEEDED(dialog->Show(GetActiveWindow())))
    {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dialog->GetResult(&item)) && item != nullptr)
        {
            result = shellItemPath(item);
            item->Release();
        }
    }

    dialog->Release();
    return result;
}

EString showFolderDialog(const EString& caption, const EString& dir)
{
    ComInitGuard com;
    if (!com.available)
    {
        return EString();
    }

    IFileOpenDialog* dialog = nullptr;
    const HRESULT createResult = CoCreateInstance(
        CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(&dialog));
    if (FAILED(createResult) || dialog == nullptr)
    {
        return EString();
    }

    applyCommonDialogOptions(dialog, FOS_PICKFOLDERS);
    applyDialogTitleAndDir(dialog, caption, dir);

    EString result;
    if (SUCCEEDED(dialog->Show(GetActiveWindow())))
    {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dialog->GetResult(&item)) && item != nullptr)
        {
            result = shellItemPath(item);
            item->Release();
        }
    }

    dialog->Release();
    return result;
}

#endif // _WIN32

} // namespace

EString EFileDialog::getOpenFileName(const EString& caption,
                                     const EString& dir,
                                     const EString& filter)
{
#ifdef _WIN32
    std::vector<EString> paths;
    if (!showOpenDialog(false, caption, dir, filter, paths) || paths.empty())
    {
        return EString();
    }
    return paths.front();
#else
    (void)caption;
    (void)dir;
    (void)filter;
    return EString();
#endif
}

EStringList EFileDialog::getOpenFileNames(const EString& caption,
                                          const EString& dir,
                                          const EString& filter)
{
#ifdef _WIN32
    std::vector<EString> paths;
    showOpenDialog(true, caption, dir, filter, paths);
    return paths;
#else
    (void)caption;
    (void)dir;
    (void)filter;
    return EStringList();
#endif
}

EString EFileDialog::getSaveFileName(const EString& caption,
                                     const EString& dir,
                                     const EString& filter,
                                     const EString& defaultFileName)
{
#ifdef _WIN32
    return showSaveDialog(caption, dir, filter, defaultFileName);
#else
    (void)caption;
    (void)dir;
    (void)filter;
    (void)defaultFileName;
    return EString();
#endif
}

EString EFileDialog::getExistingDirectory(const EString& caption,
                                          const EString& dir)
{
#ifdef _WIN32
    return showFolderDialog(caption, dir);
#else
    (void)caption;
    (void)dir;
    return EString();
#endif
}
