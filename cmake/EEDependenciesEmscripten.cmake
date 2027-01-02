# EEditor-open Emscripten (WebAssembly) dependency paths
#
# 由 cmake/EEToolchainEmscripten.cmake 选定工具链后，CMake 自动定义 EMSCRIPTEN，
# 顶层 CMakeLists.txt 据此进入 wasm 分支并包含本文件。
#
# 约定：每个第三方库固定为 DIR / INCLUDE / LIB / BIN 变量。
# 路径可通过 DEPEND_DIR 缓存变量整体覆盖。

set(DEPEND_DIR "${CMAKE_SOURCE_DIR}/Depend"
    CACHE PATH "Path of Depend hub")

set(DEPEND_BUILD_TYPE "wasm")

# ---- imgui (docking, 源码编译) ----
# ExeWeb/CMakeLists.txt 据此编译 imgui_docking 静态库
# （INCLUDE_DIR 即源码根目录；lib/bin 不在源码目录取用，产物由 build 生成）。
set(IMGUI_DIR         "${DEPEND_DIR}/imgui/imgui-1.93.1-docking")
set(IMGUI_INCLUDE_DIR "${IMGUI_DIR}")
set(IMGUI_LIB_DIR     "${IMGUI_DIR}/lib")
set(IMGUI_BIN_DIR     "${IMGUI_DIR}/bin")

# ---- imgui_md + md4c (源码编译, 插件详情 Markdown 渲染) ----
set(IMGUI_MD_SOURCE_DIR "${DEPEND_DIR}/imgui/imgui_md")
set(MD4C_SOURCE_DIR    "${DEPEND_DIR}/imgui/md4c/src")

if(NOT EXISTS "${IMGUI_MD_SOURCE_DIR}/imgui_md.cpp"
   OR NOT EXISTS "${MD4C_SOURCE_DIR}/md4c.c")
    message(FATAL_ERROR
        "imgui_md/md4c source not found: ${IMGUI_MD_SOURCE_DIR}, ${MD4C_SOURCE_DIR}")
endif()

# ---- nlohmann/json (header-only) ----
set(NLOHMANN_JSON_DIR         "${DEPEND_DIR}/nlohmann-json")
set(NLOHMANN_JSON_INCLUDE_DIR "${NLOHMANN_JSON_DIR}")
set(NLOHMANN_JSON_LIB_DIR     "${NLOHMANN_JSON_DIR}/lib")
set(NLOHMANN_JSON_BIN_DIR     "${NLOHMANN_JSON_DIR}/bin")

if(NOT EXISTS "${NLOHMANN_JSON_INCLUDE_DIR}/nlohmann/json.hpp")
    message(FATAL_ERROR
        "nlohmann/json not found: "
        "${NLOHMANN_JSON_INCLUDE_DIR}/nlohmann/json.hpp")
endif()

if(NOT EXISTS "${IMGUI_INCLUDE_DIR}/imgui.h")
    message(FATAL_ERROR "imgui docking source not found: ${IMGUI_INCLUDE_DIR}")
endif()
