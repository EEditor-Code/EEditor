set(TARGET_NAME ExeReflection)

# ---- tree-sitter / tree-sitter-cpp ----
if(TREE_SITTER_INCLUDE_DIR AND EXISTS "${TREE_SITTER_INCLUDE_DIR}/tree_sitter/api.h")
    set(_ts_include "${TREE_SITTER_INCLUDE_DIR}")
    if(WIN32)
        set(_ts_runtime_debug "${TREE_SITTER_LIB_DIR}/tree-sitterd.lib")
        set(_ts_runtime_release "${TREE_SITTER_LIB_DIR}/tree-sitter.lib")
        set(_ts_cpp_debug "${TREE_SITTER_LIB_DIR}/tree-sitter-cppd.lib")
        set(_ts_cpp_release "${TREE_SITTER_LIB_DIR}/tree-sitter-cpp.lib")
    else()
        find_library(_ts_runtime_debug NAMES tree-sitter
            PATHS "${TREE_SITTER_LIB_DIR}" NO_DEFAULT_PATH)
        set(_ts_runtime_release "${_ts_runtime_debug}")
        find_library(_ts_cpp_debug NAMES tree-sitter-cpp
            PATHS "${TREE_SITTER_LIB_DIR}" NO_DEFAULT_PATH)
        set(_ts_cpp_release "${_ts_cpp_debug}")
    endif()
else()
    find_path(_ts_include tree_sitter/api.h)
    find_library(_ts_runtime_release NAMES tree-sitter)
    set(_ts_runtime_debug "${_ts_runtime_release}")
    find_library(_ts_cpp_release NAMES tree-sitter-cpp)
    set(_ts_cpp_debug "${_ts_cpp_release}")
endif()

if(NOT _ts_include OR NOT _ts_runtime_release OR NOT _ts_cpp_release)
    message(FATAL_ERROR
        "tree-sitter not found. Set TREE_SITTER_INCLUDE_DIR/TREE_SITTER_LIB_DIR.")
endif()

if(NOT TARGET tree_sitter::runtime)
    add_library(tree_sitter::runtime STATIC IMPORTED)
    set_target_properties(tree_sitter::runtime PROPERTIES
        IMPORTED_LOCATION_DEBUG "${_ts_runtime_debug}"
        IMPORTED_LOCATION_RELEASE "${_ts_runtime_release}"
        IMPORTED_LOCATION_RELWITHDEBINFO "${_ts_runtime_release}"
        IMPORTED_LOCATION_MINSIZEREL "${_ts_runtime_release}"
        INTERFACE_INCLUDE_DIRECTORIES "${_ts_include}")
endif()

if(NOT TARGET tree_sitter::cpp)
    add_library(tree_sitter::cpp STATIC IMPORTED)
    set_target_properties(tree_sitter::cpp PROPERTIES
        IMPORTED_LOCATION_DEBUG "${_ts_cpp_debug}"
        IMPORTED_LOCATION_RELEASE "${_ts_cpp_release}"
        IMPORTED_LOCATION_RELWITHDEBINFO "${_ts_cpp_release}"
        IMPORTED_LOCATION_MINSIZEREL "${_ts_cpp_release}"
        INTERFACE_INCLUDE_DIRECTORIES "${_ts_include}")
endif()

add_executable(${TARGET_NAME}
    main.cpp
    ReflectionConfig.cpp
    ReflectionCache.cpp
    TreeSitterParser.cpp
    CppInfo.cpp
    AutogenCodeGenerator.cpp)

target_link_libraries(${TARGET_NAME} PRIVATE
    LibCommon
    tree_sitter::cpp
    tree_sitter::runtime)

target_include_directories(${TARGET_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${NLOHMANN_JSON_INCLUDE_DIR})

if(MSVC)
    target_compile_options(${TARGET_NAME} PRIVATE /utf-8 /W3)
    target_compile_definitions(${TARGET_NAME} PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
endif()

set_target_properties(${TARGET_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

install(TARGETS ${TARGET_NAME} RUNTIME DESTINATION bin)
