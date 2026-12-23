// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef DEFINE_LIB_VSG
#define DEFINE_LIB_VSG 1

/*
 * 跨平台导出宏(与 LibCommon 的 COMMON_DLL 同款约定)。
 * - Windows: 构建 LibVsg 时定义 LIBVSG_EXPORT => dllexport；使用方默认 dllimport。
 * - GCC/Clang: 默认可见性导出(配合 -fvisibility=hidden 时仍可导出本库符号)。
 * - NO_DLL_STATEMENT: 强制空宏(用于静态库或仅生成 compile_commands 的场景)。
 */
#ifdef NO_DLL_STATEMENT
    #define LIBVSG_DLL
#elif defined(_WIN32)
    #ifdef LIBVSG_EXPORT
        #define LIBVSG_DLL __declspec(dllexport)
    #else
        #define LIBVSG_DLL __declspec(dllimport)
    #endif
#elif defined(__GNUC__) || defined(__clang__)
    #define LIBVSG_DLL __attribute__((visibility("default")))
#else
    #define LIBVSG_DLL
#endif

#endif // DEFINE_LIB_VSG
