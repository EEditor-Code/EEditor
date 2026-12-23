set(TARGET_NAME Plugin3DVsg)

if(NOT WIN32)
    message(STATUS "Plugin3DVsg currently builds only on Windows (LibVsg/vsgXchange are Windows-only)")
    return()
endif()

file(GLOB_RECURSE PLUGIN_3DVSG_SRC CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB_RECURSE PLUGIN_3DVSG_HDR CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.h")

add_library(${TARGET_NAME} SHARED ${PLUGIN_3DVSG_SRC} ${PLUGIN_3DVSG_HDR})

target_compile_definitions(${TARGET_NAME} PRIVATE
    EXPORT_Plugin3DVsg
    # vsgXchange 共享库导入宏(见 vsgXchange/Export.h); vsgXchange_FOUND 为 reader 注册约定宏
    VSGXCHANGE_SHARED_LIBRARY
    vsgXchange_FOUND)

# 依赖: LibCommon + LibVsg(以 PUBLIC 传递 vsg/vsgImGui 的 include 目录、VSG_SHARED_LIBRARY 等宏
#       与 Vulkan 链接) + vsg + vsgImGui + vsgXchange(显式列出, 供后续 3D 视图/模型读取直接使用)。
target_link_libraries(${TARGET_NAME} PRIVATE
    LibCommon
    LibVsg
    debug "${VSG_LIB_DIR}/vsgd.lib" optimized "${VSG_LIB_DIR}/vsg.lib"
    debug "${VSGIMGUI_LIB_DIR}/vsgImGuid.lib" optimized "${VSGIMGUI_LIB_DIR}/vsgImGui.lib"
    debug "${VSGXCHANGE_LIB_DIR}/vsgXchanged.lib" optimized "${VSGXCHANGE_LIB_DIR}/vsgXchange.lib")

# 插件根目录：允许 #include <Items/...>；Items/ 头目录；vsg 生态头目录
target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/Items"
    "${VSG_INCLUDE_DIR}"
    "${VSGIMGUI_INCLUDE_DIR}"
    "${VSGIMGUI_INCLUDE_DIR}/vsgImGui"
    "${VSGXCHANGE_INCLUDE_DIR}")

# 运行时 DLL 复制到插件输出目录(ExeUI 加载插件前会把该目录加入 PATH)。
# vsgXchange.dll 依赖 assimp-vc143-mtd.dll(debug 运行时, 与 vsgXchange 安装目录一起放)。
# 按配置只拷对应的一套。
set(_vsgxchange_runtime_dll
    "$<IF:$<CONFIG:Debug>,${VSGXCHANGE_BIN_DIR}/vsgXchanged.dll,${VSGXCHANGE_BIN_DIR}/vsgXchange.dll>")
set(_vsgxchange_assimp_dll "${VSGXCHANGE_BIN_DIR}/assimp-vc143-mtd.dll")
add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${_vsgxchange_runtime_dll}" "$<TARGET_FILE_DIR:${TARGET_NAME}>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${_vsgxchange_assimp_dll}" "$<TARGET_FILE_DIR:${TARGET_NAME}>"
    COMMENT "Copy vsgXchange runtime DLLs")

if(MSVC)
    target_compile_options(${TARGET_NAME} PRIVATE /utf-8 /W3)
    target_compile_definitions(${TARGET_NAME} PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
endif()

# 调试库名带 d 后缀，供 EPluginLoader 按 <PluginName>d.dll 查找
# 与 ExeReflection/LibCommon 的 build/bin/<Config> 布局对齐：
# EPluginLoader 会扫描 <exeDir>/<PluginName>/ 下的插件库。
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

# 生成 ExeReflection JSON 与 Items/*.h 的反射/autogen(当前无 Items，生成空注册函数)
ee_add_reflection(${TARGET_NAME})

# Resource/ 下的文件 → <build>/<target>/<target>Resource_autogen.h (无 Resource 目录时直接返回)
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

install(FILES
    "${_vsgxchange_runtime_dll}"
    "${_vsgxchange_assimp_dll}"
    DESTINATION bin/${TARGET_NAME})
