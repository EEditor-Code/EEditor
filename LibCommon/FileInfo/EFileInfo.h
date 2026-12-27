// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef E_FILE_INFO_H
#define E_FILE_INFO_H

#include <DefineLibCommon.h>
#include <SmartPtr/ESmartPtr.h>
#include <Variant/EString.h>

#include <vector>

/**文件/目录信息: 路径查询、存在性、类型、修改时间、目录枚举。
 * 路径以 UTF-8 存放在 EString 中; 实际文件系统操作基于 std::filesystem。*/
class EFileInfo;
typedef ESmartPtr<EFileInfo> EFileInfoPtr;
typedef std::vector<EFileInfoPtr> EFileInfoPtrList;
class COMMON_DLL EFileInfo : public Referenced
{
public:
    enum TYPE
    {
        DIR = 0,
        FILE = 1
    };

    explicit EFileInfo(const EString& path);
    virtual ~EFileInfo();

    /**禁止拷贝构造: 本类由 ESmartPtr 管理生命周期(创建需显式路径)。*/
    EFileInfo(const EFileInfo&) = delete;
    /**赋值: 按路径复制(供 EVariant 值语义/反射属性 OnSet 写回等场景使用)。*/
    EFileInfo& operator=(const EFileInfo& value);

    /**路径类型: 目录返回 DIR, 其他(普通文件/不存在)返回 FILE。*/
    TYPE getType() const;
    /**最后修改时间(本地时区, "YYYY-MM-DD HH:MM:SS"); 失败返回空串。*/
    EString getModifiedTimeStr() const;
    /**文件名(含扩展名); 路径以分隔符结尾时返回空串。*/
    EString getBaseName() const;
    /**文件名去掉最后一个扩展名(如 a.tar.gz -> a.tar)。*/
    EString getBaseNameWithoutExtension() const;

    /**完整路径(构造时传入的原样路径)。
     * EVariant::FILE_INFO 的序列化(存路径字符串)与属性面板显示都依赖它。*/
    EString getFilePath() const;

    /**所属目录(不含末尾分隔符; 路径里没有分隔符时返回空串)*/
    EString getDir() const;

    /**扩展名(不含点; 无扩展名或 ".gitignore" 这类隐藏文件返回空串)*/
    EString getExtension() const;

    /**枚举目录下的普通文件。
     *  extension: 目标扩展名(不含点, 大小写不敏感; 空 = 不过滤)。
     *  返回按完整路径排序; 目录不存在/无权限时返回空列表。*/
    static EFileInfoPtrList getFileNameListInDir(const EString& path,
                                                 const EString& extension = "",
                                                 bool ifRecurve = true);

    /**当前可执行文件所在目录(UTF-8); 失败返回空串。*/
    static EString getExeDirFullName();

    /**可写数据根目录: exe 同级可写时用 exe 目录, 否则用当前用户数据目录
     *  (Windows: %APPDATA%/EEditor; Linux: $XDG_DATA_HOME/EEditor 或 ~/.local/share/EEditor)。
     *  首次调用解析并缓存(线程安全)。*/
    static EString getWritableDataDir();

    /**路径是否存在(文件或目录)。*/
    bool exist() const;

protected:
    EString m_filePath;
};

#endif // E_FILE_INFO_H
