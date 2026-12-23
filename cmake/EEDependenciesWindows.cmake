# EEditor-open Windows dependency paths
#
# 约定：每个第三方库固定为 DIR / INCLUDE / LIB / BIN 四个变量。
# 路径可通过 DEPEND_DIR 缓存变量整体覆盖。

set(DEPEND_DIR "${CMAKE_SOURCE_DIR}/Depend"
    CACHE PATH "Path of Depend hub")

set(DEPEND_BUILD_TYPE "install_vs2022_x64")

# ---- tree-sitter / tree-sitter-cpp ----
set(TREE_SITTER_DIR         "${DEPEND_DIR}/tree-sitter-cpp/tree-sitter-cpp-0.23.4/${DEPEND_BUILD_TYPE}")
set(TREE_SITTER_INCLUDE_DIR "${TREE_SITTER_DIR}/include")
set(TREE_SITTER_LIB_DIR     "${TREE_SITTER_DIR}/lib")
set(TREE_SITTER_BIN_DIR     "${TREE_SITTER_DIR}/bin")

# ---- imgui (docking) ----
# Windows 桌面端不单独定义：imgui 头文件/库来自预编译的 vsgImGui（见下方 VSGIMGUI_*，
# 内置 imgui 1.92.9-docking）。

# ---- imgui_md (Markdown 渲染器, 预编译静态库) ----
# 独立工程见 Depend/imgui/imgui_md/CMakeLists.txt（imgui_md + md4c 编译为 imgui_md.lib；
# include 目录同时提供 imgui_md.h 与 md4c.h）。
set(IMGUI_MD_DIR         "${DEPEND_DIR}/imgui/imgui_md/${DEPEND_BUILD_TYPE}")
set(IMGUI_MD_INCLUDE_DIR "${IMGUI_MD_DIR}/include")
set(IMGUI_MD_LIB_DIR     "${IMGUI_MD_DIR}/lib")
set(IMGUI_MD_BIN_DIR     "${IMGUI_MD_DIR}/bin")

# ---- nlohmann/json (header-only) ----
set(NLOHMANN_JSON_DIR         "${DEPEND_DIR}/nlohmann-json")
set(NLOHMANN_JSON_INCLUDE_DIR "${NLOHMANN_JSON_DIR}")
set(NLOHMANN_JSON_LIB_DIR     "${NLOHMANN_JSON_DIR}/lib")
set(NLOHMANN_JSON_BIN_DIR     "${NLOHMANN_JSON_DIR}/bin")

# ---- VulkanSceneGraph (VSG) 生态 ----
# 编译好的库拷贝自 EEditor2/Depend/vsg，安装目录名为 install_vs2019_x64
# (vsgImGui 实际来自 EEditor2 的 install_shared_vs2022_x64 共享库构建)。
# 版本组合 / 编译来源 / 使用方必须定义的宏 见 Depend/vsg/readme.md。
set(VSG_BUILD_TYPE "install_vs2019_x64")

set(VSG_DIR         "${DEPEND_DIR}/vsg/VulkanSceneGraph-1.1.15/${VSG_BUILD_TYPE}")
set(VSG_INCLUDE_DIR "${VSG_DIR}/include")
set(VSG_LIB_DIR     "${VSG_DIR}/lib")
set(VSG_BIN_DIR     "${VSG_DIR}/bin")

set(VSGIMGUI_DIR         "${DEPEND_DIR}/vsg/vsgImGui-0.7.0-docking/${VSG_BUILD_TYPE}")
set(VSGIMGUI_INCLUDE_DIR "${VSGIMGUI_DIR}/include")
set(VSGIMGUI_LIB_DIR     "${VSGIMGUI_DIR}/lib")
set(VSGIMGUI_BIN_DIR     "${VSGIMGUI_DIR}/bin")

set(VSGXCHANGE_DIR         "${DEPEND_DIR}/vsg/vsgXchange-1.1.9/${VSG_BUILD_TYPE}")
set(VSGXCHANGE_INCLUDE_DIR "${VSGXCHANGE_DIR}/include")
set(VSGXCHANGE_LIB_DIR     "${VSGXCHANGE_DIR}/lib")
set(VSGXCHANGE_BIN_DIR     "${VSGXCHANGE_DIR}/bin")

if(NOT EXISTS "${TREE_SITTER_INCLUDE_DIR}/tree_sitter/api.h"
   OR NOT EXISTS "${TREE_SITTER_INCLUDE_DIR}/tree_sitter_cpp.h")
    message(FATAL_ERROR
        "tree-sitter not found: ${TREE_SITTER_INCLUDE_DIR}")
endif()

if(NOT EXISTS "${NLOHMANN_JSON_INCLUDE_DIR}/nlohmann/json.hpp")
    message(FATAL_ERROR
        "nlohmann/json not found: "
        "${NLOHMANN_JSON_INCLUDE_DIR}/nlohmann/json.hpp")
endif()

if(NOT EXISTS "${VSG_INCLUDE_DIR}/vsg/all.h")
    message(FATAL_ERROR "VulkanSceneGraph not found: ${VSG_INCLUDE_DIR}")
endif()

if(NOT EXISTS "${VSGIMGUI_INCLUDE_DIR}/vsgImGui/RenderImGui.h")
    message(FATAL_ERROR "vsgImGui not found: ${VSGIMGUI_INCLUDE_DIR}")
endif()

if(NOT EXISTS "${IMGUI_MD_INCLUDE_DIR}/imgui_md.h")
    message(FATAL_ERROR "imgui_md not found: ${IMGUI_MD_INCLUDE_DIR}")
endif()
