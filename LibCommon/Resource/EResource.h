// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef E_RESOURCE_H
#define E_RESOURCE_H

#include <DefineLibCommon.h>
#include <Variant/EString.h>

#include <cstddef>
#include <vector>

/**
 * @brief 与 UI 框架无关的通用资源载体(插件资源字节的承载结构)
 *
 * 两种来源:
 * - Path:   文件系统路径
 * - Memory: 资源原始字节(资源数据编译进插件 DLL, 完全自包含)
 *
 * format 对 Memory 来源有意义("svg"/"png"/"json" 等), 供下游解码/解析。
 */
struct COMMON_DLL EResource
{
    enum SourceType
    {
        Path,
        Memory
    };

    SourceType source = Path;
    EString path;                     ///< Path 来源:文件系统路径
    std::vector<unsigned char> data;  ///< Memory 来源:资源原始字节
    EString format;                   ///< 格式标记,如 "svg"/"json"(Memory 来源需要)

    static EResource fromPath(const EString& p);
    static EResource fromMemory(const unsigned char* bytes, size_t len, const EString& fmt);

    /**资源是否有效(Path 非空,或 Memory 有数据)*/
    bool isValid() const;
};

#endif // E_RESOURCE_H
