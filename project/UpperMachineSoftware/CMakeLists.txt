cmake_minimum_required(VERSION 3.16)
project(UpperMachineSoftware VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Qt 自动工具（.ui/.qrc 可选；没有时会自动忽略）
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

option(UPPER_MACHINE_BUILD_TESTS "Build unit tests" OFF)

# ---------------------------------------------------------------------------
# Qt 5.15 依赖定位
#   与 EEditor-open 的 Depend 约定兼容：
#     Depend/qt/qt-src-5.15.2/install_vs2019_x64
#   本机还没有把 Qt 放进 EEditor-open/Depend 时，回退到 EEditor2 的 Depend。
#   也可以显式指定：
#     cmake -S . -B build -DQT_DIR=<Qt 前缀>  或  -DCMAKE_PREFIX_PATH=<Qt 前缀>
# ---------------------------------------------------------------------------
set(DEPEND_BUILD_TYPE "install_vs2019_x64" CACHE STRING "Depend 构建类型目录名")
set(EE_OPEN_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." CACHE PATH "EEditor-open 根目录")

if(NOT QT_DIR)
    foreach(_cand IN ITEMS
        "${EE_OPEN_ROOT}/Depend/qt/qt-src-5.15.2/${DEPEND_BUILD_TYPE}"
        "${EE_OPEN_ROOT}/../EEditor2/Depend/qt/qt-src-5.15.2/${DEPEND_BUILD_TYPE}")
        if(EXISTS "${_cand}/lib/cmake/Qt5/Qt5Config.cmake")
            set(QT_DIR "${_cand}")
            break()
        endif()
    endforeach()
endif()

if(QT_DIR)
    # 与 EEditor2/source/CMakeLists.txt 相同的 Qt 变量定义，便于统一排查
    set(Qt5Widgets_DIR "${QT_DIR}/lib/cmake/Qt5Widgets")
    set(Qt5Gui_DIR     "${QT_DIR}/lib/cmake/Qt5Gui")
    set(Qt5Core_DIR    "${QT_DIR}/lib/cmake/Qt5Core")
    set(QT_INCLUDE_DIR "${QT_DIR}/include")
    set(QT_LIB_DIR     "${QT_DIR}/lib")
    set(QT_BIN_DIR     "${QT_DIR}/bin")
    list(PREPEND CMAKE_PREFIX_PATH "${QT_DIR}")
    message(STATUS "[UpperMachineSoftware] Qt: ${QT_DIR}")
else()
    message(STATUS "[UpperMachineSoftware] Qt: 使用系统/CMAKE_PREFIX_PATH 中的 Qt5")
endif()

find_package(Qt5 5.15 REQUIRED COMPONENTS Core Gui Widgets)

# ---------------------------------------------------------------------------
# 源码：上层软件代码放在 src/ 下（.cpp/.h/.ui/.qrc 自动收集）
# ---------------------------------------------------------------------------
file(GLOB_RECURSE UPPER_MACHINE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.ui"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.qrc"
)

if(NOT UPPER_MACHINE_SOURCES)
    message(FATAL_ERROR
        "未找到源码：请把上层软件的 .cpp/.h/.ui/.qrc 放到 "
        "${CMAKE_CURRENT_SOURCE_DIR}/src/ 下")
endif()

if(WIN32)
    add_executable(UpperMachineSoftware WIN32 ${UPPER_MACHINE_SOURCES})
else()
    add_executable(UpperMachineSoftware ${UPPER_MACHINE_SOURCES})
endif()

target_include_directories(UpperMachineSoftware PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src")

target_link_libraries(UpperMachineSoftware PRIVATE Qt5::Widgets)

if(MSVC)
    target_compile_options(UpperMachineSoftware PRIVATE /utf-8 /W3)
    target_compile_definitions(UpperMachineSoftware PRIVATE
        _CRT_SECURE_NO_WARNINGS
        NOMINMAX)
endif()

set_target_properties(UpperMachineSoftware PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:UpperMachineSoftware>"
    VS_DEBUGGER_ENVIRONMENT "PATH=${QT_BIN_DIR};%PATH%")

install(TARGETS UpperMachineSoftware RUNTIME DESTINATION bin)

if(UPPER_MACHINE_BUILD_TESTS AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/CMakeLists.txt")
    enable_testing()
    add_subdirectory(tests)
endif()
