set(TARGET_NAME LibVsg)

if(NOT WIN32)
    message(STATUS "LibVsg currently builds only on Windows")
    return()
endif()

find_package(Vulkan REQUIRED)

file(GLOB_RECURSE LIBVSG_SRC CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB_RECURSE LIBVSG_HDR CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.h")

add_library(${TARGET_NAME} SHARED ${LIBVSG_SRC} ${LIBVSG_HDR})

target_compile_definitions(${TARGET_NAME} PRIVATE LIBVSG_EXPORT)

# vsg / vsgImGui 是共享库：宏与 include 目录作为 PUBLIC 契约传给所有使用方(插件)。
# IMGUI_USER_CONFIG 必须覆盖每一处包含 imgui 头的 TU(见 Depend/vsg/readme.md)。
target_compile_definitions(${TARGET_NAME} PUBLIC
    VSG_SHARED_LIBRARY
    VSGIMGUI_SHARED_LIBRARY
    "IMGUI_USER_CONFIG=<vsgImGui/Export.h>")

target_include_directories(${TARGET_NAME}
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:include/${TARGET_NAME}>
        "${VSG_INCLUDE_DIR}"
        "${VSGIMGUI_INCLUDE_DIR}"
        "${VSGIMGUI_INCLUDE_DIR}/vsgImGui")

target_link_libraries(${TARGET_NAME} PUBLIC
    LibCommon
    debug "${VSG_LIB_DIR}/vsgd.lib" optimized "${VSG_LIB_DIR}/vsg.lib"
    debug "${VSGIMGUI_LIB_DIR}/vsgImGuid.lib" optimized "${VSGIMGUI_LIB_DIR}/vsgImGui.lib"
    Vulkan::Vulkan)

if(MSVC)
    target_compile_options(${TARGET_NAME} PRIVATE /utf-8 /W3)
    target_compile_definitions(${TARGET_NAME} PRIVATE
        _CRT_SECURE_NO_WARNINGS
        NOMINMAX)
endif()

set_target_properties(${TARGET_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

# vsg / vsgImGui 运行时 DLL 与 LibVsg 同放 exe 目录(bin/):
# EPluginLoader 加载插件前会 SetDllDirectory(exeDir), 各插件加载 LibVsg.dll 时其依赖按默认
# 搜索顺序即可命中。按配置只拷对应的一套(Debug 用带 d 后缀的 vsg-17d.dll / vsgImGuid.dll)。
set(_vsg_runtime_dll "$<IF:$<CONFIG:Debug>,${VSG_BIN_DIR}/vsg-17d.dll,${VSG_BIN_DIR}/vsg-17.dll>")
set(_vsgimgui_runtime_dll "$<IF:$<CONFIG:Debug>,${VSGIMGUI_BIN_DIR}/vsgImGuid.dll,${VSGIMGUI_BIN_DIR}/vsgImGui.dll>")
add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${_vsg_runtime_dll}" "$<TARGET_FILE_DIR:${TARGET_NAME}>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${_vsgimgui_runtime_dll}" "$<TARGET_FILE_DIR:${TARGET_NAME}>"
    COMMENT "Copy VSG / vsgImGui runtime DLLs")

install(TARGETS ${TARGET_NAME}
    RUNTIME DESTINATION bin
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib)

install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/"
    DESTINATION include/${TARGET_NAME}
    FILES_MATCHING PATTERN "*.h")

install(FILES
    "${_vsg_runtime_dll}"
    "${_vsgimgui_runtime_dll}"
    DESTINATION bin)
