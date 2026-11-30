# EEditor-open reflection helper
#
# ee_add_reflection(<target> [OUTPUT_DIR <dir>])
#
# Generates <target>_reflection.json for ExeReflection (one file for all
# build configurations) and optionally adds a <target>_reflection build target.
#
# Conventions:
#   * headers     : ${CMAKE_CURRENT_SOURCE_DIR}/Items/*.h
#   * index roots : LibCommon + all Plugin*/Items + current Items
#   * plugin name : equals the CMake target name
#   * output dir  : ${CMAKE_CURRENT_BINARY_DIR}/<target> (unless overridden)

function(_ee_json_escape out value)
    string(REPLACE "\\" "\\\\" value "${value}")
    string(REPLACE "\"" "\\\"" value "${value}")
    string(REPLACE "\n" "\\n" value "${value}")
    string(REPLACE "\r" "\\r" value "${value}")
    string(REPLACE "\t" "\\t" value "${value}")
    set(${out} "${value}" PARENT_SCOPE)
endfunction()

function(_ee_json_array out)
    set(_items "")
    foreach(_item IN LISTS ARGN)
        _ee_json_escape(_esc "${_item}")
        if(_items)
            string(APPEND _items ", ")
        endif()
        string(APPEND _items "\"${_esc}\"")
    endforeach()
    set(${out} "[${_items}]" PARENT_SCOPE)
endfunction()

function(_ee_abs_path out value base)
    if(NOT IS_ABSOLUTE "${value}")
        set(value "${base}/${value}")
    endif()
    get_filename_component(value "${value}" ABSOLUTE)
    file(TO_CMAKE_PATH "${value}" value)
    set(${out} "${value}" PARENT_SCOPE)
endfunction()

function(ee_add_reflection target_name)
    cmake_parse_arguments(ARG "" "OUTPUT_DIR" "" ${ARGN})

    if(ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR
            "ee_add_reflection: unknown arguments: ${ARG_UNPARSED_ARGUMENTS}")
    endif()
    if(NOT target_name)
        message(FATAL_ERROR "ee_add_reflection: target is required")
    endif()
    if(NOT TARGET ${target_name})
        message(FATAL_ERROR
            "ee_add_reflection: target not found: ${target_name}")
    endif()

    # 插件名 = target 名
    set(_plugin_name "${target_name}")

    # 输出目录：默认 <binary>/<target>
    if(NOT ARG_OUTPUT_DIR)
        set(ARG_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/${target_name}")
    endif()
    _ee_abs_path(_output_dir "${ARG_OUTPUT_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")

    # 输入头：固定 Items/*.h
    file(GLOB _headers CONFIGURE_DEPENDS
         "${CMAKE_CURRENT_SOURCE_DIR}/Items/*.h")
    list(SORT _headers)

    set(_norm_headers "")
    foreach(_h IN LISTS _headers)
        _ee_abs_path(_h_abs "${_h}" "${CMAKE_CURRENT_SOURCE_DIR}")
        list(APPEND _norm_headers "${_h_abs}")
    endforeach()
    list(REMOVE_DUPLICATES _norm_headers)

    # 索引根：LibCommon + 所有 Plugin*/Items + 当前 Items
    if(EE_REFLECTION_INDEX_ROOTS)
        set(_index_roots ${EE_REFLECTION_INDEX_ROOTS})
    else()
        file(GLOB _plugin_items LIST_DIRECTORIES true
             "${PROJECT_SOURCE_DIR}/Plugin*/Items")
        set(_index_roots "${PROJECT_SOURCE_DIR}/LibCommon" ${_plugin_items})
    endif()
    list(APPEND _index_roots "${CMAKE_CURRENT_SOURCE_DIR}/Items")

    set(_norm_roots "")
    foreach(_r IN LISTS _index_roots)
        _ee_abs_path(_r_abs "${_r}" "${CMAKE_CURRENT_SOURCE_DIR}")
        if(EXISTS "${_r_abs}")
            list(APPEND _norm_roots "${_r_abs}")
        endif()
    endforeach()
    list(REMOVE_DUPLICATES _norm_roots)
    list(SORT _norm_roots)

    # JSON
    _ee_json_array(_headers_json ${_norm_headers})
    _ee_json_array(_roots_json ${_norm_roots})
    _ee_json_escape(_output_json "${_output_dir}")
    _ee_json_escape(_plugin_json "${_plugin_name}")

    set(_json_content "{\n")
    string(APPEND _json_content "  \"schemaVersion\": 1,\n")
    string(APPEND _json_content "  \"headers\": ${_headers_json},\n")
    string(APPEND _json_content "  \"indexRoots\": ${_roots_json},\n")
    string(APPEND _json_content "  \"outputDir\": \"${_output_json}\",\n")
    string(APPEND _json_content "  \"pluginName\": \"${_plugin_json}\"\n")
    string(APPEND _json_content "}\n")

    # 所有配置共用一份 JSON
    set(_json_file
        "${CMAKE_CURRENT_BINARY_DIR}/${target_name}_reflection.json")
    file(WRITE "${_json_file}" "${_json_content}")

    # 输出目录加入插件 include 路径
    target_include_directories(${target_name} PRIVATE "${_output_dir}")

    message(STATUS "Reflection config: ${_json_file}")
    message(STATUS "Reflection output: ${_output_dir}")

    # 生成 target：构建插件前运行 ExeReflection --config
    if(TARGET ${target_name}_reflection)
        message(FATAL_ERROR
            "ee_add_reflection: target ${target_name}_reflection already exists")
    endif()

    add_custom_target(${target_name}_reflection
        COMMAND $<TARGET_FILE:ExeReflection> --config "${_json_file}"
        DEPENDS ExeReflection ${_norm_headers}
        COMMENT "Generate reflection for ${target_name}"
        VERBATIM)

    add_dependencies(${target_name} ${target_name}_reflection)
endfunction()
