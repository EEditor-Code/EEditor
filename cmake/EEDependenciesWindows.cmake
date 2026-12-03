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

# ---- imgui (docking, static library) ----
set(IMGUI_SOURCE_DIR  "${DEPEND_DIR}/imgui/imgui-1.93.1-docking")
set(IMGUI_DIR         "${DEPEND_DIR}/imgui/imgui-docking-1.93.1/${DEPEND_BUILD_TYPE}")
set(IMGUI_INCLUDE_DIR "${IMGUI_DIR}/include")
set(IMGUI_LIB_DIR     "${IMGUI_DIR}/lib")
set(IMGUI_BIN_DIR     "${IMGUI_DIR}/bin")

# ---- nlohmann/json (header-only) ----
set(NLOHMANN_JSON_DIR         "${DEPEND_DIR}/nlohmann-json")
set(NLOHMANN_JSON_INCLUDE_DIR "${NLOHMANN_JSON_DIR}")
set(NLOHMANN_JSON_LIB_DIR     "${NLOHMANN_JSON_DIR}/lib")
set(NLOHMANN_JSON_BIN_DIR     "${NLOHMANN_JSON_DIR}/bin")

if(NOT EXISTS "${TREE_SITTER_INCLUDE_DIR}/tree_sitter/api.h"
   OR NOT EXISTS "${TREE_SITTER_INCLUDE_DIR}/tree_sitter_cpp.h")
    message(FATAL_ERROR
        "tree-sitter not found: ${TREE_SITTER_INCLUDE_DIR}")
endif()

if(NOT EXISTS "${IMGUI_INCLUDE_DIR}/imgui.h")
    message(FATAL_ERROR
        "imgui headers not found: ${IMGUI_INCLUDE_DIR}")
endif()

if(NOT EXISTS "${IMGUI_LIB_DIR}/imguiDocking.lib"
   OR NOT EXISTS "${IMGUI_LIB_DIR}/imguiDockingd.lib")
    message(FATAL_ERROR
        "imgui libraries not found: ${IMGUI_LIB_DIR}")
endif()

if(NOT EXISTS "${NLOHMANN_JSON_INCLUDE_DIR}/nlohmann/json.hpp")
    message(FATAL_ERROR
        "nlohmann/json not found: "
        "${NLOHMANN_JSON_INCLUDE_DIR}/nlohmann/json.hpp")
endif()
