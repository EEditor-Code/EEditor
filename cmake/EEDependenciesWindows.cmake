# EEditor-open Windows dependency paths
#
# 约定：每个第三方库固定为 DIR / INCLUDE / LIB / BIN 四个变量。
# 路径可通过 DEPEND_DIR 缓存变量整体覆盖。

set(DEPEND_DIR "${CMAKE_SOURCE_DIR}/Depend"
    CACHE PATH "Path of Depend hub")

set(DEPEND_BUILD_TYPE "install_vs2019_x64")

# ---- libclang / LLVM ----
set(CLANG_DIR         "${DEPEND_DIR}/llvm/llvm-18.1.4-installed/${DEPEND_BUILD_TYPE}")
set(CLANG_INCLUDE_DIR "${CLANG_DIR}/include")
set(CLANG_LIB_DIR     "${CLANG_DIR}/lib")
set(CLANG_BIN_DIR     "${CLANG_DIR}/bin")

# ---- nlohmann/json (header-only) ----
set(NLOHMANN_JSON_DIR         "${DEPEND_DIR}/nlohmann-json")
set(NLOHMANN_JSON_INCLUDE_DIR "${NLOHMANN_JSON_DIR}")
set(NLOHMANN_JSON_LIB_DIR     "${NLOHMANN_JSON_DIR}/lib")
set(NLOHMANN_JSON_BIN_DIR     "${NLOHMANN_JSON_DIR}/bin")

if(NOT EXISTS "${CLANG_INCLUDE_DIR}/clang-c/Index.h")
    message(FATAL_ERROR
        "libclang not found: ${CLANG_INCLUDE_DIR}/clang-c/Index.h")
endif()

if(NOT EXISTS "${NLOHMANN_JSON_INCLUDE_DIR}/nlohmann/json.hpp")
    message(FATAL_ERROR
        "nlohmann/json not found: "
        "${NLOHMANN_JSON_INCLUDE_DIR}/nlohmann/json.hpp")
endif()
