# EEditor-open resource helper
#
# ee_add_resource(<target>)
#
# Generates <build>/<target>/<target>Resource_autogen.h from
# <plugin>/Resource/* and makes the plugin target depend on it.
#
# Conventions:
#   * resource dir : ${CMAKE_CURRENT_SOURCE_DIR}/Resource (top-level files)
#   * output dir   : ${CMAKE_BINARY_DIR}/<target> (shared by all configurations)
#   * plugin name  : equals the CMake target name
#
# The generator runs on every build (like ee_add_reflection). pyResource.py
# skips rewriting unchanged headers, so the plugin is not recompiled unless a
# resource actually changed; adding or deleting a resource is also picked up.

function(ee_add_resource target_name)
    if(NOT target_name)
        message(FATAL_ERROR "ee_add_resource: target is required")
    endif()
    if(NOT TARGET ${target_name})
        message(FATAL_ERROR "ee_add_resource: target not found: ${target_name}")
    endif()

    set(_res_dir "${CMAKE_CURRENT_SOURCE_DIR}/Resource")
    if(NOT IS_DIRECTORY "${_res_dir}")
        return()
    endif()

    if(NOT EE_PYTHON_EXECUTABLE)
        find_package(Python3 COMPONENTS Interpreter REQUIRED)
        set(EE_PYTHON_EXECUTABLE "${Python3_EXECUTABLE}" CACHE FILEPATH
            "Python interpreter used by pyResource.py" FORCE)
    endif()

    file(GLOB _res_files LIST_DIRECTORIES false CONFIGURE_DEPENDS "${_res_dir}/*")
    list(SORT _res_files)

    set(_out_dir "${CMAKE_BINARY_DIR}/${target_name}")

    add_custom_target(${target_name}_resources
        COMMAND "${EE_PYTHON_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/pyResource.py"
                "${CMAKE_BINARY_DIR}" --plugin "${target_name}"
        DEPENDS "${PROJECT_SOURCE_DIR}/pyResource.py" ${_res_files}
        COMMENT "Generate resources for ${target_name}"
        VERBATIM)

    add_dependencies(${target_name} ${target_name}_resources)
    target_include_directories(${target_name} PRIVATE "${_out_dir}")

    message(STATUS "Resource config: ${_out_dir}/${target_name}Resource_autogen.h")
endfunction()
