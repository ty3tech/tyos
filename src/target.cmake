macro(is_target_exe _target_name)
    if (${_target_name} STREQUAL ${CMAKE_PROJECT_NAME})
        temp(is_exe TRUE)
    else()
        temp(is_exe FALSE)
    endif()
endmacro()

macro(is_target_headers target)
    string(FIND "${target}" "_headers" is_headers)
endmacro()

# target: the target (lib or exe) to check
# scope_type: the type of scope: TARGET, LINK, SRC, INC, or DEF
macro(get_default_scope target scope_type scope_var)
    is_target_exe(${target})
    is_target_headers(${target})

    if (${is_exe})
        temp(${scope_var} ${EXE_${scope_type}_SCOPE})
    elseif (${is_headers})
        temp(${scope_var} ${HEADERS_${scope_type}_SCOPE})
    else()
        temp(${scope_var} ${LIB_${scope_type}_SCOPE})
    endif()
endmacro()

macro(extract_name_path out_name out_path)
    log("${ARGC}")
    log("${ARGV}")
    log("${ARGV0}")
    log("${ARGV1}")
    log("${ARGV2}")
    log("${ARGV3}")
    if (${ARGC} LESS 4)
        set(${out_path} ${CMAKE_CURRENT_LIST_DIR})
    else()
        set(${out_path} ${ARGV3})
    endif()

    if (${ARGC} LESS 3)
        get_filename_component(${out_name} ${out_path} NAME)
    else()
        set(${out_name} ${ARGV2})
    endif()
endmacro()

function(t3_add_defs)
    get_property(comp_defs GLOBAL PROPERTY T3_COMP_DEFS)
    list(APPEND comp_defs ${ARGN})
    set_property(GLOBAL PROPERTY T3_COMP_DEFS ${comp_defs})
endfunction()

function(t3_add_mods)
    if(NOT ARGN)
        message(FATAL_ERROR "No modules provided.")
    endif()

    get_property(mods_list GLOBAL PROPERTY OS_CAPS_ENABLED)

    # log("adding t3_mods: ${ARGN}")
    # if(NOT mods_list)
    #     message(FATAL_ERROR "no mods list!")
    # endif()
    list(APPEND mods_list ${ARGN})
    set_property(GLOBAL PROPERTY OS_CAPS_ENABLED ${mods_list})
    foreach (def ${ARGN})
        set(${def} 1)
        log("#define ${def}")
    endforeach ()
    # log("OS_CAPS_ENABLED set to ${mods_list}")
endfunction(t3_add_mods)

macro(check_target target)
    if("${target}" STREQUAL "")
        error("no target provided")
    elseif("${target}" STREQUAL "STATIC")
        error("creating STATIC lib")
    endif()
endmacro()

macro(t3_has_caps caps_name out_enabled)
    string(CONCAT hal_caps_name "HAL_CAPS_" ${caps_name})
    string(CONCAT os_caps_name "OS_CAPS_" ${caps_name})

    get_property(hal_caps GLOBAL PROPERTY HAL_CAPS_ENABLED)
    get_property(os_caps GLOBAL PROPERTY OS_CAPS_ENABLED)

    list(FIND hal_caps ${hal_caps_name} hal_enabled)
    list(FIND os_caps ${os_caps_name} os_enabled)

    set(${out_enabled} (${hal_enabled} AND ${os_enabled}))
endmacro()

function(t3_add_hal_caps)
    if(NOT ARGN)
        message(FATAL_ERROR "No hal_caps provided.")
    endif()

    get_property(caps_list GLOBAL PROPERTY HAL_CAPS_ENABLED)

    # log("adding hal_caps: ${ARGN}")
    # if(NOT caps_list)
    #     message(FATAL_ERROR "no hal_caps list!")
    # endif()
    log("appending HAL_CAPS: ${ARGN}")
    list(APPEND caps_list ${ARGN})
    set_property(GLOBAL PROPERTY HAL_CAPS_ENABLED ${caps_list})
    foreach (cap ${ARGN})
        set(${cap} 1)
        log("#define ${cap}")
    endforeach ()
    
    # log("HAL_CAPS_ENABLED set to ${caps_list}")
endfunction(t3_add_hal_caps)


function(t3_add_board_specs name)
    # if (NOT name OR NOT value)
    #     message(FATAL_ERROR "No board specs provided.")
    # endif()

    get_property(specs GLOBAL PROPERTY T3_BOARD_SPECS)

    # log("adding board specs: ${name}=${value}")
    if(${ARGN})
        log("added board_spec: ${name}=${ARGN}")
        
        list(APPEND specs "${name}=${ARGN}")
    else()
        list(APPEND specs "${name}")
    endif()

    set_property(GLOBAL PROPERTY T3_BOARD_SPECS ${specs})
endfunction(t3_add_board_specs)



macro(t3_include_hal_caps)
    log("t3_add_hal_caps: ${ARGN}")
    foreach (caps_file ${ARGN})
        if (EXISTS ${caps_file})
            log("including caps file: ${caps_file}")
            include(${caps_file})
        else()
            log("no caps file found: ${caps_file}")
        endif()
    endforeach()
endmacro()


function(t3_gather_includes src_root)
    # log("gathering include dirs from root: ${src_root}")
    
    file(GLOB_RECURSE lib_dirs LIST_DIRECTORIES TRUE ${src_root}/*)
    # t3_add_include_paths(${lib_dirs})
    # set_property(GLOBAL PROPERTY T3_INCLUDE_PATHS ${lib_dirs})
    foreach(lib_dir ${lib_dirs})
        if (IS_DIRECTORY ${lib_dir})
            get_filename_component(dir_name ${lib_dir} NAME)
            if (${dir_name} STREQUAL "inc")
                # log("found inc dir: ${lib_dir}")
                list(APPEND includes ${lib_dir})
            else()
                t3_gather_includes(${lib_dir})
            endif()
        endif()
        # t3_gather_includes(${lib_dir})
    endforeach()

    if (DEFINED includes)
        t3_add_include_paths(${includes})
    endif()
endfunction()


function(t3_add_include_paths)
    global_add(T3_INCLUDE_PATHS ${ARGN})
endfunction()

# ""
# "SCOPE"
# "SOURCES"
# "SCOPE [get_default_scope(TARGET)]"
function(t3_add_library lib_name)
    get_default_scope(${lib_name} TARGET def_scope)

    t3_parse_args(
        ""
        "SCOPE"
        "SOURCES"
        "${ARGN}"
        "SCOPE ${def_scope}"
    )

    if ("${__SCOPE}" STREQUAL "")
        error("failed to determine default scope for lib ${lib_name}")
    endif()

    check_target(${lib_name})
    
    log("creating LIB: ${lib_name} [${__SCOPE}] SOURCES: ${__SOURCES}")
    if (NOT "${__SOURCES}" STREQUAL "")
        add_library(${lib_name} ${__SCOPE} ${__SOURCES})
    else()
        add_library(${lib_name} ${__SCOPE})
    endif()
    t3_add_target(${lib_name})

    clear_temps()
endfunction()

macro(t3_add_executable exe_name)
    log("creating EXE: ${exe_name}")
    add_executable(${exe_name} ${ARGN})
    set(T3_EXE_NAME ${exe_name})
    t3_add_target(${exe_name})
endmacro()

macro(t3_add_target target_name)
    log("adding TARGET ${target_name} to T3_LIBS")
    global_add(T3_LIBS ${target_name})
    # get_property(libs GLOBAL PROPERTY T3_LIBS)
    # list(APPEND libs ${target_name})
    # set_property(GLOBAL PROPERTY T3_LIBS ${libs})
endmacro()


# ""
# "LINK_SCOPE"
# "LIBS"
# "LINK_SCOPE ${LIB_LINK_SCOPE}"
function(t3_target_link_libraries target)
    get_default_scope(${target} LINK def_link_scope)
    
    t3_parse_args(
        ""
        "LINK_SCOPE"
        "LIBS"
        "${ARGN}"
        "LINK_SCOPE ${def_link_scope}"
    )

    is_target_exe(${target})
    check_target(${target})

    if ("${__LIBS}" STREQUAL "")
        warn("no LIBS arg passed to t3_target_link_libraries, using ARGN: ${ARGN}")
        list(APPEND __LIBS ${ARGN})
    endif()

    __check_interface_scope(${target} __LINK_SCOPE)

    if (${is_exe})
        try_invoke(${HAL_TARGET}_link_exe ${__LIBS})

        if (${OUT_INVOKE_SUCCESS})
            log("using port specific linking exe ${target} to: ${__LIBS}")
        else()
            log("using default exe linking ${target} to: [${__LINK_SCOPE}] ${__LIBS__LIBS}")
            target_link_libraries(${target} ${__LINK_SCOPE} ${__LIBS})
        endif()
    else()
        # if (${CREATE_HEADERS_LIB})
        #     string(FIND "${target}" "_headers" is_headers)

        #     if (${is_headers} GREATER -1)
        #         # TODO: should use __LINK_SCOPE as well?
        #         log("linking headers lib ${target} to: [${HEADERS_LINK_SCOPE}] ${__LIBS}")
        #         target_link_libraries(${target} ${HEADERS_LINK_SCOPE} ${__LIBS})
        #         return()
        #     endif()
        # endif()

        log("linking target ${target} to: [${__LINK_SCOPE}] ${__LIBS}")
        target_link_libraries(${target} ${__LINK_SCOPE} ${__LIBS})
    endif()

    clear_temps()
endfunction()

macro(__check_interface_scope target scope_var)
    if (TARGET ${target})
        get_target_property(target_type ${target} TYPE)
        if ("${target_type}" STREQUAL "INTERFACE_LIBRARY")
            if (NOT "${${scope_var}}" STREQUAL "INTERFACE")
                set(${scope_var} INTERFACE)
                log("overriding ${${scope_var}} scope for INTERFACE_LIBRARY target ${target}")
            endif()
        endif()
    endif()
endmacro()

# ""
# "DEF_SCOPE"
# "DEFS"
# "DEF_SCOPE get_default_scope(DEF)"
function(t3_target_compile_definitions target)
    get_default_scope(${target} DEF def_scope)
    t3_parse_args(
        ""
        "DEF_SCOPE"
        "DEFS"
        "${ARGN}"
        "DEF_SCOPE ${def_scope}"
    )


    if ("${__DEFS}" STREQUAL "")
        warn("t3_target_compile_definitions called with no DEFS arg (got ${__DEFS}), using ARGN: ${ARGN}")
        set(__DEFS ${ARGN})
    endif()

    __check_interface_scope(${target} __DEF_SCOPE)

    target_compile_definitions(${target} ${__DEF_SCOPE} ${__DEFS})
endfunction()


# ARGUMENTS:
#   FLAGS: "(none)"
#   SINGLE_VALUE: "SCOPE INC_SCOPE"
#   MULTI_VALUE: "INC_DIRS"
#   DEFAULTS: "SCOPE ${HEADERS_TARGET_SCOPE} INC_SCOPE ${LIB_INC_SCOPE}"
function(t3_create_headers_lib lib_name)
    check_target(${lib_name})
    t3_parse_args(
        ""
        "SCOPE INC_SCOPE"
        "INC_DIRS"
        "${ARGN}"
        "SCOPE ${HEADERS_TARGET_SCOPE} INC_SCOPE ${HEADERS_INC_SCOPE}")

    set(headers_lib ${lib_name}_headers)
    log("creating headers lib: ${headers_lib} [${__SCOPE}] INC_DIRS: ${__INC_DIRS}")
    t3_add_library(${headers_lib} SCOPE ${__SCOPE})
    t3_target_include_directories(${headers_lib} INC_SCOPE ${__INC_SCOPE} INC_DIRS ${__INC_DIRS})
endfunction()

# ""
# "SCOPE INC_SCOPE DEF_SCOPE LINK_SCOPE"
# "IMPL_SOURCES INC_DIRS"
# "${ARGN}"
# "SCOPE ${LIB_TARGET_SCOPE} INC_SCOPE ${LIB_INC_SCOPE} DEF_SCOPE ${LIB_DEF_SCOPE} LINK_SCOPE ${LIB_LINK_SCOPE}"
function(t3_create_impl_lib lib_name)
    get_default_scope(${lib_name} TARGET def_target_scope)
    get_default_scope(${lib_name} INC def_inc_scope)
    get_default_scope(${lib_name} DEF def_def_scope)
    get_default_scope(${lib_name} LINK def_link_scope)

    t3_parse_args(
        ""
        "SCOPE INC_SCOPE DEF_SCOPE LINK_SCOPE"
        "IMPL_SOURCES INC_DIRS"
        "${ARGN}"
        "SCOPE ${def_target_scope} INC_SCOPE ${def_inc_scope} DEF_SCOPE ${def_def_scope} LINK_SCOPE ${def_link_scope}"
    )

    check_target(${lib_name})

    log("creating impl lib: ${lib_name}")
    t3_add_library(${lib_name} SCOPE ${__SCOPE} SOURCES ${__IMPL_SOURCES})

    # if (NOT "${__IMPL_SOURCES}" STREQUAL "")
    #     t3_target_sources(${lib_name} ${__IMPL_SOURCES})
    # endif()

    if (NOT "${__INC_DIRS}" STREQUAL "")
        t3_target_include_directories(${lib_name} INC_SCOPE ${__INC_SCOPE} INC_DIRS ${__INC_DIRS})
    endif()

    string(TOUPPER ${lib_name} target_upper)
    t3_target_compile_definitions(${lib_name} DEF_SCOPE ${__DEF_SCOPE} DEFS LIB_${target_upper}=1)

    if (${CREATE_HEADERS_LIB})
        t3_target_link_libraries(${lib_name} LINK_SCOPE ${__LINK_SCOPE} LIBS ${lib_name}_headers)
    endif()
endfunction()


# creates a headers lib and impl lib, optionally with custom sources and lib name
# ""
# "LIB_PREFIX LIB_NAME LIB_SRC_PATH SCOPE INC_SCOPE"
# "IMPL_SOURCES INC_DIRS"
# "LIB_PREFIX t3 LIB_NAME ${def_lib_name} LIB_SRC_PATH ${CMAKE_CURRENT_LIST_DIR}"
# inputs:
#   LIB_PREFIX: prefix - prefix for the lib name, i.e. t3, shared, etc. [default: t3]
#   LIB_NAME (optional): name of the lib. [default: CMAKE_CURRENT_LIST_DIR]
#   LIB_SRC_PATH (optional): the root src path of the lib. [default: CMAKE_CURRENT_LIST_DIR]
#   IMPL_SOURCES (optional): list of src files. can also be defined in outer scope. [default: all source files in lib_src_path]
# outputs:
#   OUT_LIB_PREFIX: the lib prefix
#   OUT_HEADERS_LIB: the headers lib name
#   OUT_IMPL_LIB: the impl lib name
function(t3_create_lib)
    get_filename_component(def_lib_name ${CMAKE_CURRENT_LIST_DIR} NAME)

    t3_parse_args(
        ""
        "LIB_PREFIX LIB_NAME LIB_SRC_PATH SCOPE INC_SCOPE"
        "IMPL_SOURCES INC_DIRS LINK_LIBS"
        "${ARGN}"
        "LIB_PREFIX t3 LIB_NAME ${def_lib_name} LIB_SRC_PATH ${CMAKE_CURRENT_LIST_DIR}"
    )

    temp(lib_full_name "${__LIB_PREFIX}_${__LIB_NAME}")
    set(impl_lib ${lib_full_name})
    temp(headers_lib ${lib_full_name}_headers)

    var(__LIB_NAME)
    var(__LIB_SRC_PATH)
    var(lib_full_name)
    var(headers_lib)
    var(impl_lib)

    header("CREATING LIB: ${lib_full_name}")

    if (NOT "${__IMPL_SOURCES}" STREQUAL "")
        log("got custom sources for lib: ${__LIB_NAME}")
    else()
        log("targeting all source files in ${__LIB_SRC_PATH}")            
        file(GLOB_RECURSE c_sources ${__LIB_SRC_PATH}/*.c)
        file(GLOB_RECURSE asm_sources ${__LIB_SRC_PATH}/*.S)
        list(APPEND __IMPL_SOURCES ${c_sources})
        list(APPEND __IMPL_SOURCES ${asm_sources})
    endif()

    var(__IMPL_SOURCES)
    temp(has_caps TRUE)
    foreach (src ${__IMPL_SOURCES})
        get_filename_component(req_name ${src} NAME_WLE)

        if (DEFINED reqs_${req_name})
            list(APPEND reqs reqs_${req_name})
            log("file_req: ${src} requires ${reqs}")

            foreach(req ${reqs})
                t3_has_caps(${req} has_caps)

                if (${has_caps})
                    log("file_req ${req} satisfied")
                else()
                    log("file_req ${req} missing, skipping ${src}")
                    continue()
                endif()
            endforeach()
        else()
            log("no file_reqs for ${src}")
        endif()
    endforeach ()
    
    if (${has_caps})
        log("all file_reqs satisfied. creating impl_lib: ${impl_lib}")

        list(APPEND __INC_DIRS ${__LIB_SRC_PATH}/inc)

        # if (__INC_DIRS)
        #     log("using custom include sources for lib ${__LIB_NAME}: ${__INC_DIRS}")
        #     list(APPEND inc_sources ${__INC_DIRS})
        #     # t3_target_include_directories(${headers_lib} ${__INC_DIRS})
        # endif()
        
        if (${CREATE_HEADERS_LIB})
            t3_create_headers_lib(${lib_full_name}
                SCOPE ${__SCOPE}
                INC_SCOPE ${__INC_SCOPE}
                INC_DIRS ${__INC_DIRS}
            )
            t3_create_impl_lib(${impl_lib}
                SCOPE ${__SCOPE}
                INC_SCOPE ${__INC_SCOPE}
                IMPL_SOURCES "${__IMPL_SOURCES}"
            )
        else()
            t3_create_impl_lib(${impl_lib} 
                SCOPE ${__SCOPE}
                INC_SCOPE ${__INC_SCOPE}
                IMPL_SOURCES "${__IMPL_SOURCES}"
                INC_DIRS "${__INC_DIRS}"
            )
        endif()

        t3_add_include_paths(${__INC_DIRS})
    else()
        log("skipping lib due to lack of required caps ${__LIB_NAME}")
    endif()

    if (NOT "${__LINK_LIBS}" STREQUAL "")
        t3_mirrored_link_libraries(${impl_lib} LIBS ${__LINK_LIBS})
    endif()

    t3_parse_outs("SET_PARENT_SCOPE" "LIB_PREFIX HEADERS_LIB IMPL_LIB" "" "HEADERS_LIB ${headers_lib} IMPL_LIB ${impl_lib}")

    t3_promote_common_scope_vars()
    t3_clear_args()
    clear_temps()
endfunction()

# "" 
# "SCOPE" 
# "LIBS" 
# ""
function(t3_mirrored_link_libraries TARGET)
    t3_parse_args("" "SCOPE" "LIBS" "${ARGN}" "")

    if (${ARGC} LESS 2)
        error("expected a target and at least one dependency")
    endif()
    if (${CREATE_HEADERS_LIB} AND NOT TARGET ${TARGET}_headers)
        warn("${TARGET} does not have headers")
    endif()

    if ("${__LIBS}" STREQUAL "")
        warn("no LIBS arg passed to t3_mirrored_link_libraries, using ARGN: ${ARGN}")
        list(APPEND __LIBS ${ARGN})
    endif()

    # library should depend on its own header
    # should already be done
    # target_link_libraries(${TARGET} ${SCOPE} ${TARGET}_headers)
    foreach(DEPENDENCY IN LISTS __LIBS)
        if (DEPENDENCY MATCHES ".*_headers")
            error("should not use *_headers libs with t3_mirrored_link_libraries")
        endif()
        # note, it would be nice to only add the dependency if it exists, but we do
        # not necessarily add libraries in reverse dependency order, so we do this
        # unconditionally, so this function should only be passed dependencies that
        # have headers, or link will fail with a missing library -lfoo_headers
        if (${CREATE_HEADERS_LIB} AND TARGET ${TARGET}_headers)
            if (NOT TARGET ${DEPENDENCY}_headers)
                warn("${DEPENDENCY} does not have headers")
            else()
                t3_target_link_libraries(${TARGET}_headers LIBS ${DEPENDENCY}_headers)
            endif()
        endif()
        # t3_target_link_libraries(${TARGET} ${SCOPE} ${DEPENDENCY}_headers)
        if (NOT TARGET ${DEPENDENCY})
            error("${DEPENDENCY} does not exist")
        else()
            t3_target_link_libraries(${TARGET} LIBS ${DEPENDENCY})
        endif()
    endforeach()

    clear_temps()
endfunction()


function(t3_target_sources target)
    port_invoke(target_sources ${ARGV})
    if (NOT ${OUT_INVOKE_SUCCESS})
        log("    targeting src: ${target} ${LIB_SRC_SCOPE} (${ARGN})")
        target_sources(${target} ${LIB_SRC_SCOPE} ${ARGN})
    endif()
endfunction()

# ""
# "INC_SCOPE"
# "INC_DIRS"
# "INC_SCOPE ${LIB_INC_SCOPE}"
function(t3_target_include_directories target)
    t3_parse_args(
        ""
        "INC_SCOPE"
        "INC_DIRS"
        "${ARGN}"
        "INC_SCOPE ${LIB_INC_SCOPE}"
    )

    __check_interface_scope(${target} __INC_SCOPE)
    
    log("${target} [${__INC_SCOPE}] including dirs: ${__INC_DIRS}")
    target_include_directories(${target} AFTER ${__INC_SCOPE} ${__INC_DIRS})

    clear_temps()
endfunction()


function(t3_target_source_dir target src_dir)
    file(GLOB impl_sources ${src_dir}/*.c)
    t3_target_sources(${target} ${impl_sources})
endfunction()


function(t3_is_defined def out_var)
    get_property(hal_caps GLOBAL PROPERTY HAL_CAPS_ENABLED)

    foreach (hal_cap ${hal_caps})
        if ("${def}" STREQUAL "${hal_cap}")
            log("is_defined: ${def}")
            set(${out_var} 1 PARENT_SCOPE)
            return()
        endif()
    endforeach ()
    
    get_property(comp_defs GLOBAL PROPERTY T3_COMP_DEFS)

    foreach (comp_def ${comp_defs})
        if ("${def}" STREQUAL "${comp_def}")
            log("is_defined: ${def}")
            set(${out_var} 1 PARENT_SCOPE)
            return()
        endif()
    endforeach ()

    log("${def} is not defined")
    set(${out_var} 0 PARENT_SCOPE)
endfunction()


macro(t3_target_conditional_source target scope def)
    t3_is_defined(${def} is_def)
    if (${is_def} EQUAL 1)
        log("targetting CONDITIONAL SOURCE: ${ARGN}")
        t3_target_sources(${target} ${scope} ${ARGN})
    else()
        log("skipping CONDITIONAL SOURCE: ${ARGN}")
    endif()
endmacro()
