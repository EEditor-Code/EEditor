#include "test_file_info.h"
#include "test_check.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <FileInfo/EFileInfo.h>

namespace fs = std::filesystem;

namespace
{

void createFile(const fs::path& path)
{
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    out << "x";
}

std::vector<std::string> baseNames(const EFileInfoPtrList& list)
{
    std::vector<std::string> names;
    for (const auto& info : list)
    {
        names.push_back(info->getBaseName());
    }
    std::sort(names.begin(), names.end());
    return names;
}

}

void testFileInfo()
{
    // === 纯路径解析 ===
    {
        EFileInfo info("some/dir/file.tar.gz");
        CHECK(info.getFilePath() == "some/dir/file.tar.gz");
        CHECK(info.getBaseName() == "file.tar.gz");
        CHECK(info.getBaseNameWithoutExtension() == "file.tar");
        CHECK(info.getExtension() == "gz");
        CHECK(info.getDir() == "some/dir");

        EFileInfo hidden(".gitignore");
        CHECK(hidden.getBaseName() == ".gitignore");
        CHECK(hidden.getBaseNameWithoutExtension() == ".gitignore");
        CHECK(hidden.getExtension().empty());
        CHECK(hidden.getDir().empty());

        EFileInfo bare("README");
        CHECK(bare.getBaseName() == "README");
        CHECK(bare.getBaseNameWithoutExtension() == "README");
        CHECK(bare.getExtension().empty());
    }

    // === 目录枚举 ===
    const fs::path root = fs::temp_directory_path() / "ee_fileinfo_test";
    std::error_code ec;
    fs::remove_all(root, ec);

    createFile(root / "a.h");
    createFile(root / "b.cpp");
    createFile(root / "noext");
    createFile(root / "sub" / "c.h");
    createFile(root / "sub" / "deep" / "d.txt");
    createFile(root / fs::u8path("中文目录") / fs::u8path("中文.h"));

    {
        const auto all = EFileInfo::getFileNameListInDir(root.u8string(), "", true);
        CHECK(all.size() == 6);

        const auto headers = baseNames(EFileInfo::getFileNameListInDir(root.u8string(), "h", true));
        CHECK(headers.size() == 3);
        CHECK(headers[0] == "a.h");
        CHECK(headers[1] == "c.h");
        CHECK(headers[2] == "中文.h");

        CHECK(EFileInfo::getFileNameListInDir(root.u8string(), ".h", true).size() == 3);
        CHECK(EFileInfo::getFileNameListInDir(root.u8string(), "H", true).size() == 3);

        const auto direct = EFileInfo::getFileNameListInDir(root.u8string(), "h", false);
        CHECK(direct.size() == 1);
        CHECK(direct[0]->getBaseName() == "a.h");
    }

    // === 存在性 / 类型 / 时间 ===
    {
        EFileInfo fileInfo((root / "a.h").u8string());
        CHECK(fileInfo.exist());
        CHECK(fileInfo.getType() == EFileInfo::FILE);
        CHECK(!fileInfo.getModifiedTimeStr().empty());

        EFileInfo dirInfo(root.u8string());
        CHECK(dirInfo.exist());
        CHECK(dirInfo.getType() == EFileInfo::DIR);

        EFileInfo missing((root / "missing.h").u8string());
        CHECK(!missing.exist());
        CHECK(missing.getType() == EFileInfo::FILE);
    }

    // === exe 目录 / 可写数据目录 ===
    {
        const EString exeDir = EFileInfo::getExeDirFullName();
        CHECK(!exeDir.empty());
        CHECK(fs::is_directory(fs::u8path(exeDir)));
        CHECK(!EFileInfo::getWritableDataDir().empty());
    }

    fs::remove_all(root, ec);
}
