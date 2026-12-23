// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_DefinePlugin3DVsg
#define H_DefinePlugin3DVsg 1

/*
 * 插件导出宏。
 * - Windows: 构建 Plugin3DVsg 时定义 EXPORT_Plugin3DVsg => dllexport；使用方默认 dllimport。
 * - GCC/Clang: 默认可见性导出。
 * - NO_DLL_STATEMENT: 强制空宏（静态库/测试 exe）。
 */
#ifdef NO_DLL_STATEMENT
    #define DLL_Plugin3DVsg
#elif defined(_WIN32)
    #ifdef EXPORT_Plugin3DVsg
        #define DLL_Plugin3DVsg __declspec(dllexport)
    #else
        #define DLL_Plugin3DVsg __declspec(dllimport)
    #endif
#elif defined(__GNUC__) || defined(__clang__)
    #define DLL_Plugin3DVsg __attribute__((visibility("default")))
#else
    #define DLL_Plugin3DVsg
#endif

#endif // H_DefinePlugin3DVsg
