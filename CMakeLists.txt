cmake_minimum_required(VERSION 3.16)
project(EEditor-open VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(EE_BUILD_SHARED "Build LibCommon as a shared library" ON)
option(EE_BUILD_TESTS "Build unit tests" ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# 依赖库路径按平台拆分：cmake/EEDependencies<Platform>.cmake
if(WIN32)
    include(EEDependenciesWindows)
elseif(UNIX)
    include(EEDependenciesLinux)
else()
    message(FATAL_ERROR "EEditor-open: unsupported platform")
endif()

include(EEAddReflection)

add_subdirectory(LibCommon)
add_subdirectory(ExeReflection)
add_subdirectory(PluginTemplate)

if(EE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

