set(TARGET_NAME PluginTemplate)

file(GLOB_RECURSE PLUGIN_TEMPLATE_SRC CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB_RECURSE PLUGIN_TEMPLATE_HDR CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.h")

add_library(${TARGET_NAME} SHARED ${PLUGIN_TEMPLATE_SRC} ${PLUGIN_TEMPLATE_HDR})

target_compile_definitions(${TARGET_NAME} PRIVATE EXPORT_PluginTemplate)
target_link_libraries(${TARGET_NAME} PRIVATE LibCommon)

# 插件根目录：允许 #include <Items/EItemDemo.h>
target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}")

# Items 头目录：允许 #include <EItemDemo.h>
target_include_directories(${TARGET_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Items")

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

# EPluginLoader 在 Windows 用 _DEBUG 选择 d 后缀；其他平台不区分 Debug 后缀，
# 保持 libPluginTemplate.so 名称与加载器一致。
if(WIN32)
    set_target_properties(${TARGET_NAME} PROPERTIES DEBUG_POSTFIX "d")
endif()

# 生成 ExeReflection JSON（默认输出目录 <binary>/<target>）
# ExeReflection 实现 --config 之前只生成配置，不挂运行 target。
ee_add_reflection(${TARGET_NAME})

# Resource/ 下的文件 → <build>/<target>/<target>Resource_autogen.h
ee_add_resource(${TARGET_NAME})

install(TARGETS ${TARGET_NAME}
    RUNTIME DESTINATION bin/${TARGET_NAME}
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION bin/${TARGET_NAME})
