# EEditor-open Emscripten toolchain wrapper
#
# 用法:
#   cmake -S . -B build_wasm \
#         -DCMAKE_TOOLCHAIN_FILE=cmake/EEToolchainEmscripten.cmake \
#         -DCMAKE_BUILD_TYPE=Release
#   cmake --build build_wasm
#
# 工具链位置按以下顺序查找:
#   1. -DEMSDK_DIR=<emsdk 根目录>
#   2. 环境变量 EMSDK (运行过 emsdk_env 后自动设置)
#   3. <repo>/Depend/emsdk/emsdk-*
#   4. 同级仓库 <repo>/../EEditor2/Depend/emsdk/emsdk-* (本地开发兜底)
#
# 找到后自动设置 EM_CONFIG / EMSDK_PYTHON / EMSDK_NODE,
# 无需先在 shell 中执行 emsdk_env。

if(DEFINED EMSDK_DIR AND EXISTS "${EMSDK_DIR}/upstream/emscripten/cmake/Modules/Platform/Emscripten.cmake")
    set(_ee_emsdk_dir "${EMSDK_DIR}")
else()
    set(_ee_emsdk_dir "")
    if(DEFINED ENV{EMSDK} AND EXISTS "$ENV{EMSDK}/upstream/emscripten/cmake/Modules/Platform/Emscripten.cmake")
        set(_ee_emsdk_dir "$ENV{EMSDK}")
    endif()
    if(_ee_emsdk_dir STREQUAL "")
        file(GLOB _ee_emsdk_candidates
            "${CMAKE_CURRENT_LIST_DIR}/../Depend/emsdk/emsdk-*"
            "${CMAKE_CURRENT_LIST_DIR}/../../EEditor2/Depend/emsdk/emsdk-*")
        list(SORT _ee_emsdk_candidates)
        list(REVERSE _ee_emsdk_candidates)
        foreach(_candidate IN LISTS _ee_emsdk_candidates)
            if(EXISTS "${_candidate}/upstream/emscripten/cmake/Modules/Platform/Emscripten.cmake")
                set(_ee_emsdk_dir "${_candidate}")
                break()
            endif()
        endforeach()
    endif()
endif()

if(_ee_emsdk_dir STREQUAL "")
    message(FATAL_ERROR
        "EMSDK not found. Pass -DEMSDK_DIR=<path to emsdk> or run emsdk_env first.")
endif()

file(TO_CMAKE_PATH "${_ee_emsdk_dir}" EMSDK_DIR)
set(ENV{EMSDK} "${EMSDK_DIR}")

# 让 emcc/em++ 在未运行 emsdk_env 时也能找到配置、Python 与 Node。
if(EXISTS "${EMSDK_DIR}/.emscripten")
    set(ENV{EM_CONFIG} "${EMSDK_DIR}/.emscripten")
endif()
if(NOT DEFINED ENV{EMSDK_PYTHON} OR NOT EXISTS "$ENV{EMSDK_PYTHON}")
    file(GLOB _ee_emsdk_python "${EMSDK_DIR}/python/*/python.exe")
    if(_ee_emsdk_python)
        list(GET _ee_emsdk_python 0 _ee_emsdk_python_exe)
        set(ENV{EMSDK_PYTHON} "${_ee_emsdk_python_exe}")
    endif()
endif()
if(NOT DEFINED ENV{EMSDK_NODE} OR NOT EXISTS "$ENV{EMSDK_NODE}")
    file(GLOB _ee_emsdk_node "${EMSDK_DIR}/node/*/bin/node.exe")
    if(_ee_emsdk_node)
        list(GET _ee_emsdk_node 0 _ee_emsdk_node_exe)
        set(ENV{EMSDK_NODE} "${_ee_emsdk_node_exe}")
    endif()
endif()

message(STATUS "EEditor-open: using Emscripten SDK at ${EMSDK_DIR}")
include("${EMSDK_DIR}/upstream/emscripten/cmake/Modules/Platform/Emscripten.cmake")
