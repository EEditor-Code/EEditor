#ifndef H_DefinePluginUIImgui
#define H_DefinePluginUIImgui 1

/*
 * 插件导出宏。
 * - Windows: 构建 PluginUIImgui 时定义 EXPORT_PluginUIImgui => dllexport；使用方默认 dllimport。
 * - GCC/Clang: 默认可见性导出。
 * - NO_DLL_STATEMENT: 强制空宏（静态库/测试 exe）。
 */
#ifdef NO_DLL_STATEMENT
    #define DLL_PluginUIImgui
#elif defined(_WIN32)
    #ifdef EXPORT_PluginUIImgui
        #define DLL_PluginUIImgui __declspec(dllexport)
    #else
        #define DLL_PluginUIImgui __declspec(dllimport)
    #endif
#elif defined(__GNUC__) || defined(__clang__)
    #define DLL_PluginUIImgui __attribute__((visibility("default")))
#else
    #define DLL_PluginUIImgui
#endif

#endif // H_DefinePluginUIImgui
