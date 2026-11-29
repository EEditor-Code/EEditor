// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef DEFINE_LIB_REFLECTION
#define DEFINE_LIB_REFLECTION 1

/*
 * 跨平台导出宏。
 * - Windows: 构建 LibReflection 时定义 LIB_REFLECTION_EXPORT => dllexport；使用方默认 dllimport。
 * - GCC/Clang: 默认可见性导出。
 * - NO_DLL_STATEMENT: 强制空宏(静态库或仅生成 compile_commands 的场景)。
 */
#ifdef NO_DLL_STATEMENT
    #define REFLECTION_DLL
#elif defined(_WIN32)
    #ifdef LIB_REFLECTION_EXPORT
        #define REFLECTION_DLL __declspec(dllexport)
    #else
        #define REFLECTION_DLL __declspec(dllimport)
    #endif
#elif defined(__GNUC__) || defined(__clang__)
    #define REFLECTION_DLL __attribute__((visibility("default")))
#else
    #define REFLECTION_DLL
#endif

#endif // DEFINE_LIB_REFLECTION
