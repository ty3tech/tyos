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
    get_property(inc_paths GLOBAL PROPERTY T3_INCLUDE_PATHS)
    foreach (inc_path ${ARGN})
        # log("adding global INCLUDE: ${inc_path}")
        if (${inc_path} IN_LIST inc_paths)
            # log("ignoring duplicate inc path: ${inc_path}")
        else()
            # log("appending include path: ${inc_path}")
            list(APPEND inc_paths ${inc_path})
        endif()
    endforeach()
    set_property(GLOBAL PROPERTY T3_INCLUDE_PATHS ${inc_paths})
endfunction()


macro(t3_add_library lib_name scope)
    log("creating LIB: ${lib_name} [${scope}]")
    if (${ARGN})
        add_library(${lib_name} ${scope} ${ARGN})
    else()
        add_library(${lib_name} ${scope})
    endif()
    t3_add_target(${lib_name})
endmacro()

macro(t3_add_executable exe_name)
    log("creating EXE: ${exe_name}")
    add_executable(${exe_name} ${ARGN})
    set(T3_EXE_NAME ${exe_name})
    t3_add_target(${exe_name})
endmacro()

macro(t3_add_target target_name)
    log("adding TARGET ${target_name} to T3_LIBS")
    get_property(libs GLOBAL PROPERTY T3_LIBS)
    list(APPEND libs ${target_name})
    set_property(GLOBAL PROPERTY T3_LIBS ${libs})
endmacro()


macro(t3_target_link_libraries target scope)
    if (${ARGC} LESS 3)
        error("expected a target, scope and at least one dependency")
    endif()

    if (${target} STREQUAL ${CMAKE_PROJECT_NAME})
        log("linking exe")
        temp(is_exe 1)
        set(scope ${DEFAULT_EXE_SCOPE})
    else()
        temp(is_exe 0)
        set(scope ${DEFAULT_LIB_SCOPE})
    endif()

    if (${is_exe})
        try_invoke(${HAL_TARGET}_link_exe ${ARGN})

        if (${OUT_INVOKE_SUCCESS})
            log("using port specific linking exe ${target} to: ${ARGN}")
        else()
            log("using default exe linking ${target} to: ${ARGN}")
            target_link_libraries(${target} ${scope} ${ARGN})
        endif()
    else()
        log("linking target ${target} to: [${scope}] ${ARGN}")
        target_link_libraries(${target} ${scope} ${ARGN})
    endif()

    # set(ELF_NAME ${target_name}.elf)
    # if (TARGET ${ELF_NAME})
    #     log("LINKING EXE TARGET: ${target_name} [PRIVATE]")
    #     foreach(lib ${ARGN})
    #         target_sources(${target_name} PRIVATE $<TARGET_OBJECTS:${lib}>)
    #         # target_link_libraries(
    #         #     ${ELF_NAME}
    #         #     PUBLIC
    #         #     $<TARGET_OBJECTS:${lib}>)
    #     endforeach(lib ${ARGN})
    # elseif (TARGET ${target_name})
    #     log("LINKING TARGET: ${target_name} [INTERFACE]")
    #     foreach(lib ${ARGN})
    #         log("    linking: ${target_name}->${lib}")
    #         target_sources(${target_name} PRIVATE $<TARGET_OBJECTS:${lib}>)
    #         target_link_libraries(
    #             ${target_name}
    #             PUBLIC
    #             $<TARGET_OBJECTS:${lib}>)
    #     endforeach(lib ${ARGN})
    # else()
    #     warn("unable to find link target: ${target_name}")
    # endif()
endmacro()

function(t3_target_compile_definitions target items)
    target_compile_definitions(${target} ${DEFAULT_DEF_SCOPE} ${items})
endfunction()


macro(t3_create_headers_lib lib_name)
    set(headers_lib ${lib_name}_headers)
    log("creating headers lib: ${headers_lib}")
    t3_add_library(${headers_lib} ${DEFAULT_LIB_SCOPE})
    t3_target_include_directories(${headers_lib} ${DEFAULT_INC_SCOPE} ${ARGN})
endmacro()


function(t3_create_impl_lib lib_name)
    log("creating impl lib: ${lib_name}")
    t3_add_library(${lib_name} ${DEFAULT_LIB_SCOPE})

    if (${ARGC} GREATER 1)
        t3_target_sources(${lib_name} ${DEFAULT_LIB_SCOPE} ${ARGN})
    endif()

    string(TOUPPER ${lib_name} target_upper)
    t3_target_compile_definitions(${lib_name} LIB_${target_upper}=1)
    t3_target_link_libraries(${lib_name} ${DEFAULT_LIB_SCOPE} ${lib_name}_headers)
endfunction()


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


# creates a headers lib and impl lib, optionally with custom sources and lib name
# inputs:
#   LIB_PREFIX: prefix - prefix for the lib name, i.e. t3, shared, etc. [default: t3]
#   LIB_NAME (optional): name of the lib. [default: CMAKE_CURRENT_LIST_DIR]
#   LIB_SRC_PATH (optional): the root src path of the lib. [default: CMAKE_CURRENT_LIST_DIR]
#   IMPL_SOURCES (optional): list of src files. can also be defined in outer scope. [default: all source files in lib_src_path]
# outputs:
#   OUT_LIB_PREFIX: the lib prefix
#   OUT_HEADERS_LIB: the headers lib name
#   OUT_IMPL_LIB: the impl lib name
# t3_parse_args(
#     ""
#     "LIB_PREFIX LIB_NAME LIB_SRC_PATH"
#     "IMPL_SOURCES"
#     "${ARGN}"
#     "LIB_PREFIX t3 LIB_NAME ${def_lib_name} LIB_SRC_PATH ${CMAKE_CURRENT_LIST_DIR}"
# )
macro(t3_create_lib)
    get_filename_component(def_lib_name ${CMAKE_CURRENT_LIST_DIR} NAME)

    t3_parse_args(
        ""
        "LIB_PREFIX LIB_NAME LIB_SRC_PATH"
        "IMPL_SOURCES"
        "${ARGN}"
        "LIB_PREFIX t3 LIB_NAME ${def_lib_name} LIB_SRC_PATH ${CMAKE_CURRENT_LIST_DIR}"
    )

    temp(lib_full_name "${__LIB_PREFIX}_${__LIB_NAME}")

    var(__LIB_NAME)
    var(__LIB_SRC_PATH)
    var(lib_full_name)

    header("CREATING LIB: ${lib_full_name}")

    temp(headers_lib ${lib_full_name}_headers)
    t3_create_headers_lib(${lib_full_name} ${__LIB_SRC_PATH}/inc)

    if (DEFINED inc_sources)
        log("using custom include sources for lib ${__LIB_NAME}: ${inc_sources}")
        t3_target_include_directories(${headers_lib} ${DEFAULT_INC_SCOPE} ${inc_sources})
    endif()

    temp(impl_lib ${lib_full_name})

    if (DEFINED __IMPL_SOURCES)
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
        log("all file_reqs satisfied")
        
        t3_create_impl_lib(${impl_lib} ${impl_sources})
    else()
        log("skipping lib due to lack of required caps ${__LIB_NAME}")
    endif()

    t3_parse_outs(
        ""
        "LIB_PREFIX HEADERS_LIB IMPL_LIB"
        ""
        "HEADERS_LIB ${headers_lib} IMPL_LIB ${impl_lib}"
    )

    t3_promote_common_scope_vars()
    t3_clear_args()
    clear_temps()
endmacro()


function(t3_mirrored_link_libraries TARGET SCOPE)
    if (${ARGC} LESS 3)
        message(FATAL_ERROR "expected a target, scope and at least one dependency")
    endif()
    if (NOT TARGET ${TARGET}_headers)
        message(FATAL_ERROR "${TARGET} does not have headers")
    endif()
    # library should depend on its own header
    # should already be done
    # target_link_libraries(${TARGET} ${SCOPE} ${TARGET}_headers)
    foreach(DEPENDENCY IN LISTS ARGN)
        if (DEPENDENCY MATCHES ".*_headers")
            message(FATAL_ERROR "should not use headers with pico_mirrored_target_link_libraries")
        endif()
        # note, it would be nice to only add the dependency if it exists, but we do
        # not necessarily add libraries in reverse dependency order, so we do this
        # unconditionally, so this function should only be passed dependencies that
        # have headers, or link will fail with a missing library -lfoo_headers
        t3_target_link_libraries(${TARGET}_headers ${SCOPE} ${DEPENDENCY}_headers)
        # t3_target_link_libraries(${TARGET} ${SCOPE} ${DEPENDENCY}_headers)
        t3_target_link_libraries(${TARGET} ${SCOPE} ${DEPENDENCY})
    endforeach()
endfunction()


function(t3_target_sources target scope)
    log("    targeting src: ${target} ${scope} (${ARGN})")
    target_sources(${target} ${scope} ${ARGN})
endfunction()

macro(t3_target_include_directories target scope)
    if (${ARGC} GREATER 2)
        log("${target} including dirs [${scope}]: ${ARGN}")
        target_include_directories(${target} ${scope} ${ARGN})
    endif()
endmacro()


function(t3_target_source_dir target src_dir scope)
    file(GLOB impl_sources ${src_dir}/*.c)
    t3_target_sources(${target} ${scope} ${impl_sources})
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
