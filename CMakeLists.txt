cmake_minimum_required(VERSION 3.16)
project(EEditor-open VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(EE_BUILD_SHARED "Build LibCommon as a shared library" ON)
option(EE_BUILD_TESTS "Build unit tests" ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# 依赖库路径按平台拆分：cmake/EEDependencies<Platform>.cmake
# EMSCRIPTEN 由 Emscripten 工具链自动设置（见 cmake/EEToolchainEmscripten.cmake）
if(EMSCRIPTEN)
    include(EEDependenciesEmscripten)
elseif(WIN32)
    include(EEDependenciesWindows)
elseif(UNIX)
    include(EEDependenciesLinux)
else()
    message(FATAL_ERROR "EEditor-open: unsupported platform")
endif()

include(EEAddReflection)
include(EEAddResource)

# Dear ImGui docking 源码编译(仅 Web/Emscripten 分支: opengl3/WebGL2 后端)。
# 依赖路径定义见 cmake/EEDependenciesEmscripten.cmake 的 IMGUI_*；
# Windows 端 PluginUIImgui 使用预编译的 vsg + vsgImGui 共享库(内置 imgui)。
if(EMSCRIPTEN)
    add_library(imgui_docking STATIC
        "${IMGUI_INCLUDE_DIR}/imgui.cpp"
        "${IMGUI_INCLUDE_DIR}/imgui_draw.cpp"
        "${IMGUI_INCLUDE_DIR}/imgui_tables.cpp"
        "${IMGUI_INCLUDE_DIR}/imgui_widgets.cpp"
        "${IMGUI_INCLUDE_DIR}/backends/imgui_impl_opengl3.cpp")
    target_include_directories(imgui_docking PUBLIC
        "${IMGUI_INCLUDE_DIR}"
        "${IMGUI_INCLUDE_DIR}/backends")
    # WebGL2 使用 GLES3 接口
    target_compile_definitions(imgui_docking PRIVATE IMGUI_IMPL_OPENGL_ES3)
    set_target_properties(imgui_docking PROPERTIES
        ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
endif()

# WebAssembly(Emscripten) 构建：只构建 LibCommon + ImGui UI 库 + WebConfig + ExeWeb 浏览器程序
if(EMSCRIPTEN)
    set(EE_BUILD_SHARED OFF CACHE BOOL "Build LibCommon as a shared library" FORCE)
    set(EE_BUILD_TESTS OFF CACHE BOOL "Build unit tests" FORCE)
    add_subdirectory(LibCommon)
    add_subdirectory(PluginUIImgui)
    add_subdirectory(PluginWebConfig)
    add_subdirectory(ExeWeb)
    return()
endif()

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

