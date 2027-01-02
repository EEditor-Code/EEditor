set(TARGET_NAME ExeWeb)

if(NOT EMSCRIPTEN)
    message(STATUS "ExeWeb is built only with the Emscripten toolchain")
    return()
endif()

# Emscripten 环境无法按需加载插件库：这里直接静态收集 LibCommon、PluginUIImgui、
# PluginTemplate 的源码编入 ExeWeb 可执行文件；其他插件暂不纳入。
# 反射 autogen 由桌面工具链（ExeReflection）生成，Emscripten 只使用其生成结果。
set(EE_WEB_AUTOGEN_DIR "${CMAKE_SOURCE_DIR}/build"
    CACHE PATH "Directory containing ExeReflection autogen outputs (build/PluginX)")
foreach(_web_plugin IN ITEMS PluginUIImgui PluginTemplate)
    if(NOT EXISTS "${EE_WEB_AUTOGEN_DIR}/${_web_plugin}/${_web_plugin}_autogen.hpp")
        message(FATAL_ERROR
            "Missing reflection autogen for ${_web_plugin}: "
            "${EE_WEB_AUTOGEN_DIR}/${_web_plugin}/${_web_plugin}_autogen.hpp\n"
            "Build the desktop target first so ExeReflection generates build/<Plugin>/.")
    endif()
endforeach()

# ---- imgui docking（WebGL2 / GLES3 后端，源码编译）----
add_library(imgui_docking STATIC
    "${IMGUI_INCLUDE_DIR}/imgui.cpp"
    "${IMGUI_INCLUDE_DIR}/imgui_draw.cpp"
    "${IMGUI_INCLUDE_DIR}/imgui_tables.cpp"
    "${IMGUI_INCLUDE_DIR}/imgui_widgets.cpp"
    "${IMGUI_INCLUDE_DIR}/backends/imgui_impl_opengl3.cpp")
target_include_directories(imgui_docking PUBLIC
    "${IMGUI_INCLUDE_DIR}"
    "${IMGUI_INCLUDE_DIR}/backends")
# WebGL2 使用 GLES3 接口
target_compile_definitions(imgui_docking PRIVATE IMGUI_IMPL_OPENGL_ES3)
set_target_properties(imgui_docking PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

# ---- imgui_md + md4c（插件详情 Markdown 渲染，源码编译）----
enable_language(C)
add_library(imgui_md STATIC
    "${IMGUI_MD_SOURCE_DIR}/imgui_md.cpp"
    "${MD4C_SOURCE_DIR}/md4c.c"
    "${MD4C_SOURCE_DIR}/entity.c")
target_include_directories(imgui_md PUBLIC
    "${IMGUI_MD_SOURCE_DIR}"
    "${MD4C_SOURCE_DIR}")
target_link_libraries(imgui_md PUBLIC imgui_docking)

# ---- LibCommon 源码 ----
file(GLOB_RECURSE EE_LIBCOMMON_SRC CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/LibCommon/*.cpp")
file(GLOB_RECURSE EE_LIBCOMMON_HDR CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/LibCommon/*.h")
file(GLOB_RECURSE EE_LIBCOMMON_HDR_GEN CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/LibCommon/*.hpp")

# ---- PluginUIImgui 源码（排除 Windows vsg 宿主；Web 由 ImGUIMainWindowWeb.cpp 实现）----
file(GLOB_RECURSE EE_PLUGIN_UIIMGUI_SRC CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/PluginUIImgui/*.cpp")
file(GLOB_RECURSE EE_PLUGIN_UIIMGUI_HDR CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/PluginUIImgui/*.h")
list(FILTER EE_PLUGIN_UIIMGUI_SRC EXCLUDE REGEX "Ext/ImGUIMainWindow\\.cpp$")

# ---- PluginTemplate 源码 ----
file(GLOB_RECURSE EE_PLUGIN_TEMPLATE_SRC CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/PluginTemplate/*.cpp")
file(GLOB_RECURSE EE_PLUGIN_TEMPLATE_HDR CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/PluginTemplate/*.h")

# 每个插件入口都定义 EPluginExportFunction；静态编入同一个可执行文件时按插件改名，
# 由 ExeWeb/main.cpp 直接调用改名后的出口函数完成静态加载。
foreach(_src IN LISTS EE_PLUGIN_UIIMGUI_SRC)
    if(_src MATCHES "EPluginUIImgui\\.cpp$")
        set_source_files_properties("${_src}" PROPERTIES
            COMPILE_DEFINITIONS "EPluginExportFunction=PluginUIImgui_ExportFunction")
    endif()
endforeach()
foreach(_src IN LISTS EE_PLUGIN_TEMPLATE_SRC)
    if(_src MATCHES "EPluginTemplate\\.cpp$")
        set_source_files_properties("${_src}" PROPERTIES
            COMPILE_DEFINITIONS "EPluginExportFunction=PluginTemplate_ExportFunction")
    endif()
endforeach()

add_executable(${TARGET_NAME}
    main.cpp
    shell.html
    ${EE_LIBCOMMON_SRC}
    ${EE_LIBCOMMON_HDR}
    ${EE_LIBCOMMON_HDR_GEN}
    ${EE_PLUGIN_UIIMGUI_SRC}
    ${EE_PLUGIN_UIIMGUI_HDR}
    ${EE_PLUGIN_TEMPLATE_SRC}
    ${EE_PLUGIN_TEMPLATE_HDR})

target_link_libraries(${TARGET_NAME} PRIVATE
    imgui_docking
    imgui_md)

target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/LibCommon"
    "${CMAKE_SOURCE_DIR}/PluginUIImgui"
    "${CMAKE_SOURCE_DIR}/PluginUIImgui/Nodes"
    "${CMAKE_SOURCE_DIR}/PluginTemplate"
    "${CMAKE_SOURCE_DIR}/PluginTemplate/Nodes"
    "${NLOHMANN_JSON_INCLUDE_DIR}"
    "${EE_WEB_AUTOGEN_DIR}/PluginUIImgui"
    "${EE_WEB_AUTOGEN_DIR}/PluginTemplate")

set_target_properties(${TARGET_NAME} PROPERTIES
    OUTPUT_NAME "index"
    SUFFIX ".html"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/dist")

# Emscripten 链接参数：WebGL2 + 自定义 HTML shell
target_link_options(${TARGET_NAME} PRIVATE
    "-sMIN_WEBGL_VERSION=2"
    "-sMAX_WEBGL_VERSION=2"
    "-sALLOW_MEMORY_GROWTH=1"
    "-sINITIAL_MEMORY=67108864"
    "-sSTACK_SIZE=1048576"
    "-sENVIRONMENT=web"
    "-sEXPORTED_FUNCTIONS=_main"
    "--shell-file=${CMAKE_CURRENT_SOURCE_DIR}/shell.html")

install(TARGETS ${TARGET_NAME} RUNTIME DESTINATION bin/web)
