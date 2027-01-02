cmake_minimum_required(VERSION 3.16)
project(EEditor-open VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(EE_BUILD_SHARED "Build LibCommon as a shared library" ON)
option(EE_BUILD_TESTS "Build unit tests" ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# WebAssembly(Emscripten) 构建：只引用 Emscripten 依赖并加入 ExeWeb。
# Emscripten 环境不支持按需加载插件：LibCommon / PluginUIImgui / PluginTemplate 源码由
# ExeWeb/CMakeLists.txt 静态收集；反射 autogen 使用桌面工具链的生成结果，不在此分支构建。
if(EMSCRIPTEN)
    include(EEDependenciesEmscripten)
    add_subdirectory(ExeWeb)
    return()
endif()

# 依赖库路径按平台拆分：cmake/EEDependencies<Platform>.cmake
if(WIN32)
    include(EEDependenciesWindows)
elseif(UNIX)
    include(EEDependenciesLinux)
else()
    message(FATAL_ERROR "EEditor-open: unsupported platform")
endif()

include(EEAddReflection)
include(EEAddResource)

add_subdirectory(LibCommon)
if(WIN32)
    add_subdirectory(LibVsg)
endif()
add_subdirectory(ExeReflection)
add_subdirectory(ExeCli)
add_subdirectory(ExeUI)

# 自动发现 Plugin* 插件（约定：Plugin*/CMakeLists.txt 必须存在）
file(GLOB _ee_plugin_dirs CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Plugin*")
list(SORT _ee_plugin_dirs)
foreach(_dir IN LISTS _ee_plugin_dirs)
    if(NOT IS_DIRECTORY "${_dir}")
        continue()
    endif()

    get_filename_component(_name "${_dir}" NAME)

    if(_name MATCHES "(-bak|_bak|backup|_old)$")
        message(FATAL_ERROR "备份/归档插件目录不允许放在根目录：${_name}")
    endif()
    if(NOT EXISTS "${_dir}/CMakeLists.txt")
        message(FATAL_ERROR "插件目录 ${_name} 缺少 CMakeLists.txt")
    endif()

    if(EXISTS "${_dir}/Autogen/CMakeLists.txt")
        add_subdirectory("${_dir}/Autogen")
    endif()

    message(STATUS "[plugin] add ${_name}")
    add_subdirectory("${_dir}")
endforeach()

if(EE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

