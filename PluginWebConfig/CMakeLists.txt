set(TARGET_NAME PluginWebConfig)

if(NOT EMSCRIPTEN)
    message(STATUS "PluginWebConfig is built only with the Emscripten toolchain")
    return()
endif()

add_library(${TARGET_NAME} STATIC
    WebBridge.cpp
    WebBridge.h
    WebConfigModel.cpp
    WebConfigModel.h
    WebConfigPanel.cpp
    WebConfigPanel.h)

target_link_libraries(${TARGET_NAME} PUBLIC
    LibCommon
    PluginUIImgui
    imgui_docking)

target_include_directories(${TARGET_NAME} PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}")

target_include_directories(${TARGET_NAME} PRIVATE
    "${NLOHMANN_JSON_INCLUDE_DIR}")
