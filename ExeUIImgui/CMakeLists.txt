set(TARGET_NAME ExeUIImgui)

add_executable(${TARGET_NAME} WIN32
    main.cpp
    "${IMGUI_SOURCE_DIR}/backends/imgui_impl_win32.cpp"
    "${IMGUI_SOURCE_DIR}/backends/imgui_impl_dx11.cpp")

target_include_directories(${TARGET_NAME} PRIVATE
    "${IMGUI_INCLUDE_DIR}"
    "${IMGUI_SOURCE_DIR}/backends")

target_link_libraries(${TARGET_NAME} PRIVATE
    debug "${IMGUI_LIB_DIR}/imguiDockingd.lib"
    optimized "${IMGUI_LIB_DIR}/imguiDocking.lib"
    d3d11
    dxgi
    d3dcompiler
    dwmapi)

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
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

install(TARGETS ${TARGET_NAME} RUNTIME DESTINATION bin)
