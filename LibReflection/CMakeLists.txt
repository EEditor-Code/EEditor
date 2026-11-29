set(TARGET_NAME LibReflection)

file(GLOB_RECURSE EE_REFLECTION_SRC CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB_RECURSE EE_REFLECTION_HDR CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.h")

# ---- libclang ----
if(NOT TARGET libclang::libclang)
    add_library(libclang::libclang UNKNOWN IMPORTED)

    set(_libclang_include "")
    set(_libclang_library "")
    set(_libclang_dll "")

    if(EE_LLVM_ROOT AND EXISTS "${EE_LLVM_ROOT}/include/clang-c/Index.h")
        set(_libclang_include "${EE_LLVM_ROOT}/include")
        if(WIN32)
            set(_libclang_library "${EE_LLVM_ROOT}/lib/libclang.lib")
            if(EXISTS "${EE_LLVM_ROOT}/bin/libclang.dll")
                set(_libclang_dll "${EE_LLVM_ROOT}/bin/libclang.dll")
            endif()
        else()
            find_library(_libclang_library NAMES clang libclang
                PATHS "${EE_LLVM_ROOT}/lib" NO_DEFAULT_PATH)
        endif()
    else()
        find_path(_libclang_include clang-c/Index.h)
        find_library(_libclang_library NAMES clang libclang)
    endif()

    if(NOT _libclang_include OR NOT _libclang_library)
        message(FATAL_ERROR
            "libclang not found. Set EE_LLVM_ROOT to an LLVM install containing "
            "include/clang-c/Index.h and lib/libclang.")
    endif()

    set_target_properties(libclang::libclang PROPERTIES
        IMPORTED_LOCATION "${_libclang_library}"
        INTERFACE_INCLUDE_DIRECTORIES "${_libclang_include}")
endif()

add_library(${TARGET_NAME} SHARED ${EE_REFLECTION_SRC} ${EE_REFLECTION_HDR})
target_compile_definitions(${TARGET_NAME} PRIVATE LIB_REFLECTION_EXPORT)
target_link_libraries(${TARGET_NAME} PRIVATE LibCommon libclang::libclang)

# ClangFunction.h 公开包含 clang-c/Index.h，libclang 的头路径需传给使用方
target_include_directories(${TARGET_NAME}
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<BUILD_INTERFACE:${_libclang_include}>
        $<INSTALL_INTERFACE:include/${TARGET_NAME}>)

if(MSVC)
    target_compile_options(${TARGET_NAME} PRIVATE /utf-8 /W3)
    target_compile_definitions(${TARGET_NAME} PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
endif()

set_target_properties(${TARGET_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

# libclang.dll 必须与 LibReflection.dll 及使用方 exe 同目录
if(WIN32 AND _libclang_dll)
    add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${_libclang_dll}" "$<TARGET_FILE_DIR:${TARGET_NAME}>/"
        COMMENT "Copy libclang.dll next to LibReflection"
        VERBATIM)
endif()

install(TARGETS ${TARGET_NAME}
    RUNTIME DESTINATION bin
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib)

install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/"
    DESTINATION include/${TARGET_NAME}
    FILES_MATCHING PATTERN "*.h")

if(WIN32 AND _libclang_dll)
    install(FILES "${_libclang_dll}" DESTINATION bin)
endif()
