# EEditor-open Dear ImGui (docking) helper
#
# 以前 Windows 构建链接 Depend 中预编译的 imguiDocking.lib。
# 现在统一改为从源码编译（Windows / Emscripten 共用同一份源码），
# 只需提供 imgui docking 源码目录（默认放在 Depend/imgui/ 下）。
#
# ee_resolve_imgui_source()  解析 IMGUI_SOURCE_DIR（cache 变量可覆盖）
# ee_add_imgui_target(<t>)   创建静态库 target（核心 + 本平台后端）

function(ee_resolve_imgui_source)
    if(IMGUI_SOURCE_DIR AND EXISTS "${IMGUI_SOURCE_DIR}/imgui.h")
        return()
    endif()

    set(_ee_imgui_base "${DEPEND_DIR}/imgui")
    set(_ee_imgui_candidates
        "${_ee_imgui_base}/imgui-1.93.1-docking"
        "${_ee_imgui_base}/imgui-1.92.9-docking"
        "${_ee_imgui_base}/imgui-1.93.0-docking"
        "$ENV{EE_IMGUI_SOURCE_DIR}")

    foreach(_candidate IN LISTS _ee_imgui_candidates)
        if(_candidate AND EXISTS "${_candidate}/imgui.h")
            set(IMGUI_SOURCE_DIR "${_candidate}" CACHE PATH
                "Dear ImGui docking source directory" FORCE)
            message(STATUS "ImGui source: ${_candidate}")
            return()
        endif()
    endforeach()

    message(FATAL_ERROR
        "Dear ImGui docking source not found under ${_ee_imgui_base}. "
        "Put a docking branch checkout at ${_ee_imgui_base}/imgui-1.92.9-docking "
        "or pass -DIMGUI_SOURCE_DIR=<dir>.")
endfunction()

function(ee_add_imgui_target target_name)
    if(TARGET ${target_name})
        return()
    endif()

    ee_resolve_imgui_source()

    set(_ee_imgui_src
        "${IMGUI_SOURCE_DIR}/imgui.cpp"
        "${IMGUI_SOURCE_DIR}/imgui_draw.cpp"
        "${IMGUI_SOURCE_DIR}/imgui_tables.cpp"
        "${IMGUI_SOURCE_DIR}/imgui_widgets.cpp")

    if(EMSCRIPTEN)
        list(APPEND _ee_imgui_src
            "${IMGUI_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp")
    elseif(WIN32)
        list(APPEND _ee_imgui_src
            "${IMGUI_SOURCE_DIR}/backends/imgui_impl_win32.cpp"
            "${IMGUI_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp")
    endif()

    add_library(${target_name} STATIC ${_ee_imgui_src})

    target_include_directories(${target_name} PUBLIC
        "${IMGUI_SOURCE_DIR}"
        "${IMGUI_SOURCE_DIR}/backends")

    if(EMSCRIPTEN)
        # WebGL2 使用 GLES3 接口
        target_compile_definitions(${target_name} PRIVATE IMGUI_IMPL_OPENGL_ES3)
    endif()

    if(WIN32 AND NOT EMSCRIPTEN)
        # 若未设置 VULKAN_SDK 环境变量，尝试 Depend/vulkan/VulkanSDK-*（与 EEditor2 布局一致）
        if(NOT DEFINED ENV{VULKAN_SDK} OR NOT EXISTS "$ENV{VULKAN_SDK}")
            file(GLOB _ee_vulkan_sdks
                "${DEPEND_DIR}/vulkan/VulkanSDK-*"
                "${CMAKE_SOURCE_DIR}/../EEditor2/Depend/vulkan/VulkanSDK-*")
            list(SORT _ee_vulkan_sdks)
            list(REVERSE _ee_vulkan_sdks)
            foreach(_vk_sdk IN LISTS _ee_vulkan_sdks)
                if(EXISTS "${_vk_sdk}/Include/vulkan/vulkan.h")
                    set(ENV{VULKAN_SDK} "${_vk_sdk}")
                    message(STATUS "Vulkan SDK: ${_vk_sdk}")
                    break()
                endif()
            endforeach()
        endif()
        find_package(Vulkan REQUIRED)
        target_compile_definitions(${target_name} PRIVATE VK_USE_PLATFORM_WIN32_KHR=1)
        target_link_libraries(${target_name} PUBLIC Vulkan::Vulkan dwmapi)
    endif()

    if(MSVC)
        target_compile_options(${target_name} PRIVATE /utf-8 /W3)
        target_compile_definitions(${target_name} PRIVATE
            _CRT_SECURE_NO_WARNINGS
            NOMINMAX
            WIN32_LEAN_AND_MEAN)
    endif()

    set_target_properties(${target_name} PROPERTIES
        ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
endfunction()
