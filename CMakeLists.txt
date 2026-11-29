cmake_minimum_required(VERSION 3.16)
project(EEditor-open VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(EE_BUILD_SHARED "Build LibCommon as a shared library" ON)
option(EE_BUILD_TESTS "Build unit tests" ON)

# libclang 位置（LibReflection 依赖）
set(EE_LLVM_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/Depend/llvm/llvm-18.1.4-installed/install_vs2019_x64"
    CACHE PATH "LLVM installation root (include/clang-c and lib/libclang)")

add_subdirectory(LibCommon)
add_subdirectory(LibReflection)
add_subdirectory(ExeReflection)

if(EE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

