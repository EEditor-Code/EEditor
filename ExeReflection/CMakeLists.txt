set(TARGET_NAME ExeReflection)

# ---- libclang ----
if(NOT TARGET libclang::libclang)
    add_library(libclang::libclang UNKNOWN IMPORTED)

    set(_libclang_include "")
    set(_libclang_library "")
    set(_libclang_dll "")

    if(CLANG_INCLUDE_DIR AND EXISTS "${CLANG_INCLUDE_DIR}/clang-c/Index.h")
        set(_libclang_include "${CLANG_INCLUDE_DIR}")
        if(WIN32)
            set(_libclang_library "${CLANG_LIB_DIR}/libclang.lib")
            if(EXISTS "${CLANG_BIN_DIR}/libclang.dll")
                set(_libclang_dll "${CLANG_BIN_DIR}/libclang.dll")
            endif()
        else()
            find_library(_libclang_library NAMES clang libclang
                PATHS "${CLANG_LIB_DIR}" NO_DEFAULT_PATH)
        endif()
    else()
        find_path(_libclang_include clang-c/Index.h)
        find_library(_libclang_library NAMES clang libclang)
    endif()

    if(NOT _libclang_include OR NOT _libclang_library)
        message(FATAL_ERROR
            "libclang not found. Set CLANG_INCLUDE_DIR/CLANG_LIB_DIR to an "
            "LLVM install containing clang-c/Index.h and libclang.")
    endif()

    set_target_properties(libclang::libclang PROPERTIES
        IMPORTED_LOCATION "${_libclang_library}"
        INTERFACE_INCLUDE_DIRECTORIES "${_libclang_include}")
endif()

add_executable(${TARGET_NAME}
    main.cpp
    ReflectionConfig.cpp
    CppInfo.cpp
    ClangFunction.cpp
    AutogenCodeGenerator.cpp)

target_link_libraries(${TARGET_NAME} PRIVATE LibCommon libclang::libclang)
target_include_directories(${TARGET_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${NLOHMANN_JSON_INCLUDE_DIR})

if(MSVC)
    target_compile_options(${TARGET_NAME} PRIVATE /utf-8 /W3)
    target_compile_definitions(${TARGET_NAME} PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
endif()

set_target_properties(${TARGET_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# libclang.dll 必须与 ExeReflection.exe 同目录
if(WIN32 AND _libclang_dll)
    add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${_libclang_dll}" "$<TARGET_FILE_DIR:${TARGET_NAME}>/"
        COMMENT "Copy libclang.dll next to ExeReflection"
        VERBATIM)
endif()

install(TARGETS ${TARGET_NAME} RUNTIME DESTINATION bin)

if(WIN32 AND _libclang_dll)
    install(FILES "${_libclang_dll}" DESTINATION bin)
endif()
