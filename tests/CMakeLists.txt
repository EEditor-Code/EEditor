add_executable(ee_tests
    tests_main.cpp
    test_smart_ptr.cpp
    test_enode_tree.cpp
    test_enode_model.cpp
    test_emanager.cpp
    test_eid.cpp
    test_etimer.cpp
    test_emainthreadpolling.cpp
    test_enode_meta.cpp
    test_autogen.cpp
    test_reflection_cache.cpp
    test_file_info.cpp
    test_plugin_loader.cpp
    test_matrix_scale.cpp
    test_string_util.cpp
    test_default_init.cpp
    test_i18n.cpp
    test_ecommand_manager.cpp
    test_evariant.cpp
    test_serializer.cpp
    test_document.cpp
    # 测试 ENodeDemo 的 autogen：直接编译同一份源文件与生成头
    "${PROJECT_SOURCE_DIR}/PluginTemplate/Nodes/ENodeDemo.cpp"
    # 测试反射缓存：直接编译 ReflectionCache 实现
    "${PROJECT_SOURCE_DIR}/ExeReflection/ReflectionCache.cpp")
target_link_libraries(ee_tests PRIVATE LibCommon)
target_include_directories(ee_tests PRIVATE
    "${PROJECT_SOURCE_DIR}/LibCommon"
    "${PROJECT_SOURCE_DIR}/ExeReflection"
    "${PROJECT_SOURCE_DIR}/PluginTemplate/Nodes"
    "${CMAKE_BINARY_DIR}/PluginTemplate"
    "${NLOHMANN_JSON_INCLUDE_DIR}")

# testPluginLoader() 在运行时从 exe 目录加载 PluginTemplate.dll
add_dependencies(ee_tests PluginTemplate)
if(TARGET PluginTemplate_reflection)
    add_dependencies(ee_tests PluginTemplate_reflection)
endif()

if(MSVC)
    target_compile_options(ee_tests PRIVATE /utf-8 /W3)
    target_compile_definitions(ee_tests PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
endif()

set_target_properties(ee_tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

add_test(NAME ee_tests COMMAND ee_tests)
