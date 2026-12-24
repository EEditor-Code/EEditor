set(TARGET_NAME PluginUIImgui)

if(EMSCRIPTEN)
    # Web(WebAssembly) 构建：编译为静态库，供 ExeWeb 链接。
    # 不含 Windows 端 vsg+vsgImGui 宿主(ImGUIMainWindow.cpp)与动态库插件入口(EPluginUIImgui.cpp)；
    # ImGui 宿主由 Ext/ImGUIMainWindowWeb.cpp 提供(WebGL2/OpenGL3 + Emscripten 输入)。
    file(GLOB_RECURSE PLUGIN_UIIMGUI_SRC CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
    file(GLOB_RECURSE PLUGIN_UIIMGUI_HDR CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/*.h")
    list(FILTER PLUGIN_UIIMGUI_SRC EXCLUDE REGEX "Ext/ImGUIMainWindow\\.cpp$")
    list(FILTER PLUGIN_UIIMGUI_SRC EXCLUDE REGEX "EPluginUIImgui\\.cpp$")

    add_library(${TARGET_NAME} STATIC
        ${PLUGIN_UIIMGUI_SRC}
        ${PLUGIN_UIIMGUI_HDR})

    target_link_libraries(${TARGET_NAME} PUBLIC
        LibCommon
        imgui_docking)

    target_include_directories(${TARGET_NAME} PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CMAKE_CURRENT_SOURCE_DIR}/Items")

    # Resource/ 下的文件 → <build>/PluginUIImgui/PluginUIImguiResource_autogen.h
    ee_add_resource(${TARGET_NAME})
    return()
endif()

if(NOT WIN32)
    message(STATUS "PluginUIImgui currently builds only on Windows or Emscripten")
    return()
endif()

find_package(Vulkan REQUIRED)

file(GLOB_RECURSE PLUGIN_UIIMGUI_SRC CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB_RECURSE PLUGIN_UIIMGUI_HDR CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.h")
list(FILTER PLUGIN_UIIMGUI_SRC EXCLUDE REGEX "Ext/ImGUIMainWindowWeb\\.cpp$")

add_library(${TARGET_NAME} SHARED
    ${PLUGIN_UIIMGUI_SRC}
    ${PLUGIN_UIIMGUI_HDR})

target_compile_definitions(${TARGET_NAME} PRIVATE
    EXPORT_PluginUIImgui
    VK_USE_PLATFORM_WIN32_KHR=1)
# vsg 对象统一由 LibVsg 持有(VsgSceneUtil 单例); vsg/vsgImGui 的 include 目录、
# VSG_SHARED_LIBRARY/VSGIMGUI_SHARED_LIBRARY/IMGUI_USER_CONFIG 宏以及 vsg/vsgImGui/Vulkan
# 链接均由 LibVsg 以 PUBLIC 契约传递。
# imgui_md(Markdown 渲染器, 静态库, 依赖 md4c): 路径/校验见 cmake/EEDependenciesWindows.cmake。
target_link_libraries(${TARGET_NAME} PRIVATE
    LibCommon
    LibVsg
    debug "${IMGUI_MD_LIB_DIR}/imgui_mdd.lib" optimized "${IMGUI_MD_LIB_DIR}/imgui_md.lib")

target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/Items"
    "${IMGUI_MD_INCLUDE_DIR}")

# 运行时 vsg / vsgImGui DLL 复制到插件输出目录(ExeUI 加载插件前会把该目录加入 PATH)。
# 按配置只拷对应的一套：Debug 用带 d 后缀的 vsg-17d.dll / vsgImGuid.dll。
set(_vsg_runtime_dll "$<IF:$<CONFIG:Debug>,${VSG_BIN_DIR}/vsg-17d.dll,${VSG_BIN_DIR}/vsg-17.dll>")
set(_vsgimgui_runtime_dll "$<IF:$<CONFIG:Debug>,${VSGIMGUI_BIN_DIR}/vsgImGuid.dll,${VSGIMGUI_BIN_DIR}/vsgImGui.dll>")
add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${_vsg_runtime_dll}" "$<TARGET_FILE_DIR:${TARGET_NAME}>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${_vsgimgui_runtime_dll}" "$<TARGET_FILE_DIR:${TARGET_NAME}>"
    COMMENT "Copy VSG / vsgImGui runtime DLLs")

if(MSVC)
    target_compile_options(${TARGET_NAME} PRIVATE /utf-8 /W3)
    target_compile_definitions(${TARGET_NAME} PRIVATE
        _CRT_SECURE_NO_WARNINGS
        NOMINMAX
        WIN32_LEAN_AND_MEAN
        UNICODE
        _UNICODE)
endif()

set_target_properties(${TARGET_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY_DEBUG          "${CMAKE_BINARY_DIR}/bin/Debug/${TARGET_NAME}"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE        "${CMAKE_BINARY_DIR}/bin/Release/${TARGET_NAME}"
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_BINARY_DIR}/bin/RelWithDebInfo/${TARGET_NAME}"
    RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL     "${CMAKE_BINARY_DIR}/bin/MinSizeRel/${TARGET_NAME}"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

if(WIN32)
    set_target_properties(${TARGET_NAME} PROPERTIES DEBUG_POSTFIX "d")
endif()

# 生成 ExeReflection JSON 与 Items/*.h 的反射/autogen
ee_add_reflection(${TARGET_NAME})

# Resource/ 下的文件 → <build>/<target>/<target>Resource_autogen.h
ee_add_resource(${TARGET_NAME})

# 让 UI 宿主构建时同时产出插件，便于直接运行
foreach(_host ExeCli ExeUI)
    if(TARGET ${_host})
        add_dependencies(${_host} ${TARGET_NAME})
    endif()
endforeach()

install(TARGETS ${TARGET_NAME}
    RUNTIME DESTINATION bin/${TARGET_NAME}
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION bin/${TARGET_NAME})

# vsg / vsgImGui 运行时 DLL 与插件同目录安装(与 POST_BUILD 同口径按配置选择)。
install(FILES
    "${_vsg_runtime_dll}"
    "${_vsgimgui_runtime_dll}"
    DESTINATION bin/${TARGET_NAME})
