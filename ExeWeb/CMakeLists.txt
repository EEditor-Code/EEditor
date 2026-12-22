set(TARGET_NAME ExeWeb)

if(NOT EMSCRIPTEN)
    message(STATUS "ExeWeb is built only with the Emscripten toolchain")
    return()
endif()

add_executable(${TARGET_NAME}
    main.cpp
    shell.html)

target_link_libraries(${TARGET_NAME} PRIVATE
    LibCommon
    PluginUIImgui
    PluginWebConfig
    imgui_docking)

# 把 web_bridge.js 复制到 dist/，由 shell.html 以 <script src="web_bridge.js"> 引入
add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/web_bridge.js"
            "$<TARGET_FILE_DIR:${TARGET_NAME}>/web_bridge.js"
    COMMENT "Copy web_bridge.js to web output directory")

target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/PluginUIImgui"
    "${CMAKE_SOURCE_DIR}/PluginUIImgui/Items")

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
    "-sEXPORTED_FUNCTIONS=_main,_eeWebOnMessage"
    "-sEXPORTED_RUNTIME_METHODS=ccall"
    "--shell-file=${CMAKE_CURRENT_SOURCE_DIR}/shell.html")

install(TARGETS ${TARGET_NAME} RUNTIME DESTINATION bin/web)
