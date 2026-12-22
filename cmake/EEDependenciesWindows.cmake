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

# ---- imgui (docking, 源码编译) ----
# 由 cmake/EEImGui.cmake 的 ee_resolve_imgui_source() 在 Depend/imgui/ 下定位
# （imgui-1.93.1-docking 或 imgui-1.92.9-docking），不再依赖预编译 lib。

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

if(NOT EXISTS "${NLOHMANN_JSON_INCLUDE_DIR}/nlohmann/json.hpp")
    message(FATAL_ERROR
        "nlohmann/json not found: "
        "${NLOHMANN_JSON_INCLUDE_DIR}/nlohmann/json.hpp")
endif()
