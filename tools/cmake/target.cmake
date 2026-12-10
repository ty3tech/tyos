

macro(__is_target_headers target)
    string(FIND "${target}" "_headers" is_headers)
    if (${is_headers} GREATER -1)
        temp(is_headers TRUE)
    else()
        temp(is_headers FALSE)
    endif()
endmacro()

macro(__forward_switch_arg arg_name)
    if (NOT DEFINED __${arg_name} OR "__${${arg_name}}" STREQUAL "")
        set(${arg_name} "")
    else()
        set(${arg_name} "${arg_name}")
    endif()
endmacro()

macro(__check_target target)
    list(APPEND keywords
        "STATIC"
        "FORCE"
        "SCOPE"
        "LINK_SCOPE"
        "LIBS"
    )
    if("${target}" STREQUAL "")
        error("no target provided")
    elseif("${target}" IN_LIST keywords)
        error("creating erroneous lib with keyword name: ${target}")
    endif()
endmacro()

macro(__check_interface_scope target scope_var)
    if (TARGET ${target})
        get_target_property(target_type ${target} TYPE)
        if ("${target_type}" STREQUAL "INTERFACE_LIBRARY")
            if (NOT "${${scope_var}}" STREQUAL "INTERFACE")
                set(${scope_var} INTERFACE)
                info("overriding ${${scope_var}} scope for INTERFACE_LIBRARY target ${target}")
            endif()
        endif()
    endif()
endmacro()

macro(is_target_exe _target_name)
    if (${_target_name} STREQUAL ${CMAKE_PROJECT_NAME})
        temp(is_exe TRUE)
    else()
        temp(is_exe FALSE)
    endif()
endmacro()

# target: the target (lib or exe) to check
# scope_type: the type of scope: LIB, LINK, SRC, INC, or DEF
macro(get_default_scope target scope_type scope_var)
    is_target_exe(${target})
    __is_target_headers(${target})

    if (${is_exe})
        temp(${scope_var} ${EXE_${scope_type}_SCOPE})
    elseif (${is_headers})
        temp(${scope_var} ${HEADERS_${scope_type}_SCOPE})
    else()
        temp(${scope_var} ${LIB_${scope_type}_SCOPE})
    endif()
endmacro()

# name: the name of the definition. may be a name=value format or a single name/value
# ARGN[0]: the optional value of the definition
macro(t3_add_def name)
    info("adding definition: ${ARGN}")
    string(FIND "${name}" "=" index)
    if (${index} GREATER -1)
        # if the name contains an '=', it is a name=value format definition
        # so we need to remove the old definition from the list manually because
        # if the value has changed it won't be de-duped automatically since it's stored in that format
        global_read(defs T3_COMP_DEFS)
        foreach (def ${defs}) 
            string(FIND "${def}" "${name}" index)
            if (${index} EQUAL 0)
                # if the name is at the start of the string, we need to remove it whether it was a name=value or just a name
                info("removing previous definition: ${def}")
                global_remove(T3_COMP_DEFS ${def})
                break()
            endif()
        endforeach()
    endif()

    if("${ARGN}" STREQUAL "")
        global_add(T3_COMP_DEFS "${name}")
    else()
        global_add(T3_COMP_DEFS "${name}=${ARGN}")
    endif()
endmacro()

# TODO: merge t3_add_board_specs with t3_add_defs, right now they do the same thing and t3_add_defs is more functional
function(t3_add_defs)
    if (${ARGC} LESS 1)
        message(FATAL_ERROR "No definitions provided.")
    elseif (${ARGC} LESS_EQUAL 2)
        # if there is only one argument, it may be a single name or a name=value
        t3_add_def(${ARGN})
    else()
        # if there are multiple arguments, they are all treated as name or name=value definitions,
        # but can no longer be name (space) value pairs
        foreach (def ${ARGN})
            if (NOT "${def}" STREQUAL "")
                t3_add_def(${def})
            else()
                message(FATAL_ERROR "Empty definition provided.")
            endif()
        endforeach()
    endif()
endfunction()


macro(t3_get_def def out_var)
    get_property(comp_defs GLOBAL PROPERTY T3_COMP_DEFS)
    list(FIND comp_defs ${def} index)
    if (${index} GREATER -1)
        set(${out_var} 1)
    else()
        set(${out_var} 0)
    endif()
endmacro()

# TODO: rename, these are now called OS_CAPS
function(t3_add_mods)
    if (NOT ARGN)
        message(FATAL_ERROR "No modules provided.")
    endif()

    info("appending OS_CAPS_ENABLED: ${ARGN}")
    foreach (def ${ARGN})
        # define these in the build process in case they are used anywhere
        set(${def} 1 PARENT_SCOPE)
        info("#define ${def}")
    endforeach ()

    global_add(OS_CAPS_ENABLED ${ARGN})
endfunction(t3_add_mods)

function(t3_add_hal_caps)
    if(NOT ARGN)
        message(FATAL_ERROR "No hal_caps provided.")
    endif()

    info("appending HAL_CAPS_ENABLED: ${ARGN}")
    foreach (cap ${ARGN})
        # define these in the build process in case they are used anywhere
        set(${cap} 1)
        info("#define ${cap}")
    endforeach ()
    
    global_add(HAL_CAPS_ENABLED ${ARGN})
endfunction(t3_add_hal_caps)

# TODO: merge t3_add_defs with t3_add_board_specs, right now they do the same thing
function(t3_add_board_specs name)
    if(NOT "${ARGN}" STREQUAL "")
        info("adding board_spec: ${name}=${ARGN}")

        global_read(board_specs T3_BOARD_SPECS)
        foreach (spec in board_specs) 
            string(FIND "${spec}" "${name}=" index)
            if (${index} GREATER -1)
                string(FIND "${spec}" "=" index)
                if (${index} GREATER -1)
                    math(EXPR index "${index} + 1")
                    string(SUBSTRING "${spec}" ${index} -1 spec_value)
                    list(REMOVE_ITEM board_specs ${spec})
                    info("removing old board_spec: ${name}=${spec_value}")
                endif()
            endif()
        endforeach()
        
        global_add(T3_BOARD_SPECS "${name}=${ARGN}")
    else()
        info("added board_spec: ${name}")
        global_add(T3_BOARD_SPECS "${name}")
    endif()
endfunction(t3_add_board_specs)

macro(t3_get_board_spec name out_var)
    get_property(board_specs GLOBAL PROPERTY T3_BOARD_SPECS)
    list(FIND board_specs ${name} index)
    set(out_var "")
    if (${index} GREATER -1)
        list(GET board_specs ${index} ${out_var})
    else()
        foreach(spec ${board_specs})
            string(FIND "${spec}" "${name}" index)
            if (${index} GREATER -1)
                string(FIND "${spec}" "=" index)
                if (${index} GREATER -1)
                    math(EXPR index "${index} + 1")
                    string(SUBSTRING "${spec}" ${index} -1 ${out_var})
                    break()
                else()
                    set(${out_var} ${spec})
                endif()
                break()
            endif()
        endforeach()
    endif()
endmacro()

macro(t3_include_hal_caps)
    info("t3_add_hal_caps: ${ARGN}")
    foreach (caps_file ${ARGN})
        if (EXISTS ${caps_file})
            info("including caps file: ${caps_file}")
            include(${caps_file})
        else()
            info("no caps file found: ${caps_file}")
        endif()
    endforeach()
endmacro()

macro(t3_add_compiler_flags)
    global_add(T3_COMP_FLAGS ${ARGN})
endmacro()

macro(t3_add_linker_flags)
    global_add(T3_LINK_FLAGS ${ARGN})
endmacro()

function(t3_gather_includes src_root)
    # info("gathering include dirs from root: ${src_root}")
    
    file(GLOB_RECURSE lib_dirs LIST_DIRECTORIES TRUE ${src_root}/*)
    # t3_add_include_paths(${lib_dirs})
    # set_property(GLOBAL PROPERTY T3_INCLUDE_PATHS ${lib_dirs})
    foreach(lib_dir ${lib_dirs})
        if (IS_DIRECTORY ${lib_dir})
            get_filename_component(dir_name ${lib_dir} NAME)
            if (${dir_name} STREQUAL "inc")
                # info("found inc dir: ${lib_dir}")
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

# "FORCE"
# "SCOPE INC_SCOPE"
# "SOURCES INC_DIRS"
# "SCOPE [get_default_scope(TRGT)]"
function(t3_add_library target)
    get_default_scope(${target} TRGT trgt_scope)

    t3_parse_args(
        "FORCE"
        "SCOPE INC_SCOPE"
        "SOURCES INC_DIRS"
        "${ARGN}"
        "SCOPE ${trgt_scope}"
    )

    if ("${__SCOPE}" STREQUAL "")
        error("failed to determine default scope for lib ${target}")
    endif()

    __check_target(${target})

    __forward_switch_arg(FORCE)

    if (${T3_SEPARATE_LIBS} OR ${__FORCE})
        info("creating LIB: ${target} [${__SCOPE}] SOURCES: ${__SOURCES}")
        if (NOT "${__SOURCES}" STREQUAL "")
            add_library(${target} ${__SCOPE} ${__SOURCES})
        else()
            add_library(${target} ${__SCOPE})
        endif()
        t3_add_target(${target})
    else()
        # TODO: forget about scope?
        global_add(T3_COMBINED_SOURCES ${__SOURCES})
    endif()

    if (NOT "${__INC_DIRS}" STREQUAL "")
        t3_target_include_directories(${target} INC_SCOPE ${INC_SCOPE} INC_DIRS ${__INC_DIRS})
    endif()
    
    clear_temps()
endfunction()

# TODO: unused?
# macro(t3_add_executable exe_name)
#     info("creating EXE: ${exe_name}")
#     add_executable(${exe_name} ${ARGN})
#     set(T3_EXE_NAME ${exe_name})
#     t3_add_target(${exe_name})
# endmacro()

macro(t3_add_target target_name)
    info("adding TARGET ${target_name} to T3_LIBS")
    global_add(T3_LIBS ${target_name})
endmacro()

# "FORCE"
# "LINK_SCOPE"
# "LIBS"
# "LINK_SCOPE get_default_scope(LINK)"
function(t3_target_link_libraries target)
    get_default_scope(${target} LINK def_link_scope)

    t3_parse_args(
        "FORCE EXTERN"
        "LINK_SCOPE"
        "LIBS"
        "${ARGN}"
        "LINK_SCOPE ${def_link_scope}"
    )

    if ("${__LIBS}" STREQUAL "")
        warn("no LIBS arg passed to t3_target_link_libraries, using ARGN: ${ARGN}")
        list(APPEND __LIBS ${ARGN})
    endif()

    if (NOT ${T3_SEPARATE_LIBS} AND NOT ${__FORCE})
        if (${__EXTERN})
            info("t3_target_link_libraries called with T3_SEPARATE_LIBS off and EXTERN on, linking targets: ${__LIBS}")
            global_add(T3_LINK_LIBS ${__LIBS})
        else()
            info("t3_target_link_libraries called with T3_SEPARATE_LIBS off, ignoring link targets: ${__LIBS}")
        endif()
    else()
        info("calling t3_target_link_libraries, TARGET: ${target} LIBS: ${ARGN}")
        
        is_target_exe(${target})
        __check_target(${target})

        __check_interface_scope(${target} __LINK_SCOPE)

        if (${is_exe})
            try_invoke(${HAL_TARGET}_link_exe ${__LIBS})

            if (${OUT_INVOKE_SUCCESS})
                info("using port specific linking exe ${target} to: ${__LIBS}")
            else()
                info("using default exe linking ${target} to: [${__LINK_SCOPE}] ${__LIBS__LIBS}")
                target_link_libraries(${target} ${__LINK_SCOPE} ${__LIBS})
            endif()
        else()
            # if (${CREATE_HEADERS_LIB})
            #     string(FIND "${target}" "_headers" is_headers)

            #     if (${is_headers} GREATER -1)
            #         # TODO: should use __LINK_SCOPE as well?
            #         info("linking headers lib ${target} to: [${HEADERS_LINK_SCOPE}] ${__LIBS}")
            #         target_link_libraries(${target} ${HEADERS_LINK_SCOPE} ${__LIBS})
            #         return()
            #     endif()
            # endif()

            info("linking target ${target} to: [${__LINK_SCOPE}] ${__LIBS}")
            target_link_libraries(${target} ${__LINK_SCOPE} ${__LIBS})
        endif()

        clear_temps()
    endif()
endfunction()


# ""
# "DEF_SCOPE"
# "DEFS"
# "DEF_SCOPE get_default_scope(DEF)"
function(t3_target_compile_definitions target)
    get_default_scope(${target} DEF def_scope)
    t3_parse_args(
        "FORCE"
        "DEF_SCOPE"
        "DEFS"
        "${ARGN}"
        "DEF_SCOPE ${def_scope}"
    )

    if ("${__DEFS}" STREQUAL "")
        warn("t3_target_compile_definitions called with no DEFS arg (got ${__DEFS}), using ARGN: ${ARGN}")
        set(__DEFS ${ARGN})
    endif()

    if (${T3_SEPARATE_LIBS} OR ${__FORCE})
        __check_interface_scope(${target} __DEF_SCOPE)

        target_compile_definitions(${target} ${__DEF_SCOPE} ${__DEFS})
    else()
        t3_add_defs(${__DEFS})
    endif()
endfunction()


# ARGUMENTS:
#   FLAGS: "(none)"
#   SINGLE_VALUE: "SCOPE INC_SCOPE"
#   MULTI_VALUE: "INC_DIRS"
#   DEFAULTS: "SCOPE get_default_scope(LIB) INC_SCOPE get_default_scope(INC)"
#   OUTS: HEADERS_LIB
function(t3_create_headers_lib target)
    __check_target(${target})
    string(FIND "${target}" "_headers" is_headers)
    if (${is_headers} GREATER -1)
        set(headers_lib ${target})
    else()
        set(headers_lib ${target}_headers)
    endif()
    
    get_default_scope(${headers_lib} TRGT target_scope)
    get_default_scope(${headers_lib} INC inc_scope)

    t3_parse_args(
        "FORCE"
        "SCOPE INC_SCOPE"
        "INC_DIRS"
        "${ARGN}"
        "SCOPE ${target_scope} INC_SCOPE ${inc_scope}")

    __forward_switch_arg(FORCE)

    if (${T3_SEPARATE_LIBS} OR ${__FORCE})
        info("creating headers lib: ${headers_lib} [${__SCOPE}] INC_DIRS: ${__INC_DIRS}")
        t3_add_library(${headers_lib} ${FORCE} SCOPE ${__SCOPE} INC_SCOPE ${__INC_SCOPE} INC_DIRS ${__INC_DIRS})
    endif()

    t3_target_include_directories(${headers_lib} INC_SCOPE ${__INC_SCOPE} INC_DIRS ${__INC_DIRS})

    t3_parse_outs(TRUE "" "HEADERS_LIB" "" "HEADERS_LIB ${headers_lib}")
endfunction()

# ""
# "SCOPE INC_SCOPE DEF_SCOPE LINK_SCOPE"
# "IMPL_SOURCES INC_DIRS"
# "${ARGN}"
# "SCOPE ${LIB_TARGET_SCOPE} INC_SCOPE ${LIB_INC_SCOPE} DEF_SCOPE ${LIB_DEF_SCOPE} LINK_SCOPE ${LIB_LINK_SCOPE}"
function(t3_create_impl_lib target)
    get_default_scope(${target} TRGT def_target_scope)
    get_default_scope(${target} INC def_inc_scope)
    get_default_scope(${target} DEF def_def_scope)
    get_default_scope(${target} LINK def_link_scope)

    t3_parse_args(
        "FORCE"
        "SCOPE INC_SCOPE DEF_SCOPE LINK_SCOPE"
        "IMPL_SOURCES INC_DIRS"
        "${ARGN}"
        "SCOPE ${def_target_scope} INC_SCOPE ${def_inc_scope} DEF_SCOPE ${def_def_scope} LINK_SCOPE ${def_link_scope}"
    )

    __check_target(${target})
    __forward_switch_arg(FORCE)

    info("creating impl lib: ${target}")
    t3_add_library(${target} SCOPE ${__SCOPE} SOURCES ${__IMPL_SOURCES})

    if (NOT "${__INC_DIRS}" STREQUAL "")
        t3_target_include_directories(${target} INC_SCOPE ${__INC_SCOPE} INC_DIRS ${__INC_DIRS})
    endif()

    string(TOUPPER ${target} target_upper)
    t3_target_compile_definitions(${target} DEF_SCOPE ${__DEF_SCOPE} DEFS LIB_${target_upper}=1)

    if (${CREATE_HEADERS_LIB} AND (${T3_SEPARATE_LIBS} OR ${__FORCE}))
        t3_target_link_libraries(${target} LINK_SCOPE ${__LINK_SCOPE} LIBS ${target}_headers)
    endif()
endfunction()


# creates a headers lib and impl lib, optionally with custom sources and lib name
# ""
# "LIB_PREFIX LIB_NAME LIB_SRC_PATH SCOPE INC_SCOPE LINK_SCOPE"
# "IMPL_SOURCES SRC_DIRS INC_DIRS LINK_LIBS"
# "LIB_PREFIX t3 LIB_NAME ${def_lib_name} LIB_SRC_PATH ${CMAKE_CURRENT_LIST_DIR}"
# inputs:
#   LIB_PREFIX: prefix - prefix for the lib name, i.e. t3, shared, etc. [default: t3]
#   LIB_NAME (optional): name of the lib. [default: CMAKE_CURRENT_LIST_DIR]
#   LIB_SRC_PATH (optional): the root src path of the lib. [default: CMAKE_CURRENT_LIST_DIR]
#   SCOPE (optional): scope used to define the library. [default: LIB_TARGET_SCOPE]
#   INC_SCOPE (optional): scope used for include dirs. [default: INC_TARGET_SCOPE]
#   LINK_SCOPE (optional): scope used for link libraries. [default: LINK_TARGET_SCOPE]
#   IMPL_SOURCES (optional): list of src files. specifying this will override default behavior of dynamically finding src files. can also be defined in outer scope. [default: all source files in lib_src_path]
#   SRC_DIRS (optional): list of src directories. specifying this will override default behavior of dynamically finding src files. [default: all source files in lib_src_path]
#   INC_DIRS (optional): list of include directories. specifying this will override default behavior of dynamically finding inc dirs. [default: all source files in lib_src_path]
#   LINK_LIBS (optional): list of link libraries to link to the produced lib. can also be defined in outer scope. [default: all source files in lib_src_path]
# outputs:
#   OUT_LIB_PREFIX: the lib prefix
#   OUT_HEADERS_LIB: the headers lib name
#   OUT_IMPL_LIB: the impl lib name
function(t3_create_lib)
    if (DEFINED LIB_SRC_PATH)
        get_filename_component(def_lib_name ${LIB_SRC_PATH} NAME)
    else()
        get_filename_component(def_lib_name ${CMAKE_CURRENT_LIST_DIR} NAME)
    endif()

    get_default_scope(${def_lib_name} LINK def_link_scope)

    t3_parse_args(
        ""
        "LIB_PREFIX LIB_NAME LIB_SRC_PATH SCOPE INC_SCOPE LINK_SCOPE"
        "IMPL_SOURCES SRC_DIRS INC_DIRS LINK_LIBS"
        "${ARGN}"
        "LIB_PREFIX t3 LIB_NAME ${def_lib_name} LIB_SRC_PATH ${CMAKE_CURRENT_LIST_DIR} LINK_SCOPE ${def_link_scope}"
    )

    temp(lib_full_name "${__LIB_PREFIX}_${__LIB_NAME}")
    set(impl_lib ${lib_full_name})
    temp(headers_lib ${lib_full_name}_headers)

    var(__LIB_NAME)
    var(__LIB_SRC_PATH)
    var(__IMPL_SOURCES)
    var(lib_full_name)
    var(headers_lib)
    var(impl_lib)

    header("CREATING LIB: ${lib_full_name}")

    if (NOT "${__IMPL_SOURCES}" STREQUAL "")
        info("got custom sources for lib: ${__LIB_NAME}")
    else()
        if ("${__SRC_DIRS}" STREQUAL "")
            info("targeting all source files in ${__LIB_SRC_PATH}")            
            file(GLOB_RECURSE c_sources ${__LIB_SRC_PATH}/*.c)
            file(GLOB_RECURSE asm_sources ${__LIB_SRC_PATH}/*.S)
            list(APPEND __IMPL_SOURCES ${c_sources})
            list(APPEND __IMPL_SOURCES ${asm_sources})
        else()
            info("targeting custom source dirs for lib: ${__SRC_DIRS}")
            foreach (src_dir ${__SRC_DIRS})
                file(GLOB c_sources ${src_dir}/*.c)
                file(GLOB asm_sources ${src_dir}/*.S)
                list(APPEND __IMPL_SOURCES ${c_sources})
                list(APPEND __IMPL_SOURCES ${asm_sources})
            endforeach()
        endif()
    endif()

    var(__IMPL_SOURCES)
    temp(has_caps TRUE)
    
    if ("${__INC_DIRS}" STREQUAL "")
        info("no include dirs specified for lib: ${__LIB_NAME}, using default: ${__LIB_SRC_PATH}/inc")
        list(APPEND __INC_DIRS ${__LIB_SRC_PATH}/inc)
    endif()
    list(REMOVE_DUPLICATES __INC_DIRS)

    var(__INC_DIRS)

    # if (__INC_DIRS)
    #     info("using custom include sources for lib ${__LIB_NAME}: ${__INC_DIRS}")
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

    if (NOT "${__LINK_LIBS}" STREQUAL "")
        t3_mirrored_link_libraries(${impl_lib} SCOPE ${__LINK_SCOPE} LIBS ${__LINK_LIBS})
    endif()

    t3_parse_outs(TRUE "" "LIB_PREFIX HEADERS_LIB IMPL_LIB" "" "HEADERS_LIB ${headers_lib} IMPL_LIB ${impl_lib}")

    t3_promote_common_scope_vars()
    t3_clear_args()
    clear_temps()
endfunction()

# "FORCE EXTERN" 
# "SCOPE" 
# "LIBS" 
# ""
function(t3_mirrored_link_libraries TARGET)
    # TODO: rename SCOPE to LINK_SCOPE for consistency and clarity
    t3_parse_args("FORCE EXTERN" "SCOPE" "LIBS" "${ARGN}" "")

    if (${ARGC} LESS 2)
        error("expected a target and at least one dependency")
    endif()

    if ("${__LIBS}" STREQUAL "")
        warn("no LIBS arg passed to t3_mirrored_link_libraries, using ARGN: ${ARGN}")
        list(APPEND __LIBS ${ARGN})
    endif()

    if (NOT ${T3_SEPARATE_LIBS} AND NOT ${__FORCE})
        if (${__EXTERN})
            info("t3_mirrored_link_libraries called with T3_SEPARATE_LIBS off and EXTERN on, linking targets: ${__LIBS}")
            global_add(T3_LINK_LIBS ${__LIBS})
            if (${CREATE_HEADERS_LIB} AND TARGET ${TARGET}_headers)
                foreach(lib ${__LIBS})
                    global_add(T3_LINK_LIBS ${lib}_headers)
                endforeach()
            endif()
        else()
            info("t3_mirrored_link_libraries called with T3_SEPARATE_LIBS off, ignoring link targets: ${__LIBS}")
        endif()
    else()
        if (${CREATE_HEADERS_LIB} AND NOT TARGET ${TARGET}_headers)
            warn("${TARGET} does not have a _headers lib")
        endif()

        list(APPEND flags ${__FORCE} ${__EXTERN})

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
                    t3_target_link_libraries(${TARGET}_headers ${flags} LIBS ${DEPENDENCY}_headers)
                endif()
            endif()
            # t3_target_link_libraries(${TARGET} ${SCOPE} ${DEPENDENCY}_headers)
            if (NOT TARGET ${DEPENDENCY})
                error("${DEPENDENCY} does not exist")
            else()
                t3_target_link_libraries(${TARGET} ${flags} LIBS ${DEPENDENCY})
            endif()
        endforeach()
    endif()

    clear_temps()
endfunction()

# "FORCE"
# "SRC_SCOPE"
# "SOURCES"
# "SRC_SCOPE get_default_scope(SRC)"
function(t3_target_sources target)
    get_default_scope(${target} SRC src_scope)
    t3_parse_args("FORCE" "SRC_SCOPE" "SOURCES" "${ARGN}" "SRC_SCOPE ${src_scope}")

    port_invoke(target_sources ${ARGV})

    if (NOT ${OUT_INVOKE_SUCCESS})
        if (${T3_SEPARATE_LIBS} OR ${__FORCE})
            info("    targeting src: ${target} ${__SRC_SCOPE} (${__SOURCES})")
            target_sources(${target} ${__SRC_SCOPE} ${__SOURCES})
        else()
            global_add(T3_COMBINED_SOURCES ${__SOURCES})
        endif()
    endif()
endfunction()

# "FORCE"
# "INC_SCOPE"
# "INC_DIRS"
# "INC_SCOPE get_default_scope(INC)"
function(t3_target_include_directories target)
    get_default_scope(${target} INC inc_scope)

    t3_parse_args(
        "FORCE"
        "INC_SCOPE"
        "INC_DIRS"
        "${ARGN}"
        "INC_SCOPE ${inc_scope}"
    )

    if ("${__INC_DIRS}" STREQUAL "")
        warn("no INC_DIRS arg passed to t3_target_include_directories, using ARGN: ${ARGN}")
        set(__INC_DIRS ${ARGN})
    endif()

    if ("${__INC_DIRS}" STREQUAL "")
        error("no INC_DIRS provided")
    endif()

    if (${T3_SEPARATE_LIBS} OR ${__FORCE})
        __check_interface_scope(${target} __INC_SCOPE)
        
        info("${target} [${__INC_SCOPE}] including dirs: ${__INC_DIRS}")
        target_include_directories(${target} AFTER ${__INC_SCOPE} ${__INC_DIRS})
    else()
        # TODO: this is does not remember the INC_SCOPE when it is included later. 
        # not sure it that will be a problem, if a header is included as PRIVATE and
        # the default is PUBLIC, it will be included as PUBLIC when the combined lib
        # is created.
        t3_add_include_paths(${__INC_DIRS})
    endif()

    clear_temps()
endfunction()

# "FORCE"
# "SRC_SCOPE"
# ""
# ""
function(t3_target_source_dir target src_dir)
    t3_parse_args(
        "FORCE"
        "SRC_SCOPE"
        ""
        "${ARGN}"
        ""
    )

    file(GLOB impl_sources ${src_dir}/*.c)

    if (${T3_SEPARATE_LIBS} OR ${__FORCE})
        __forward_switch_arg(FORCE)
        t3_target_sources(${target} FORCE SRC_SCOPE ${__SRC_SCOPE} SOURCES ${impl_sources})
    else()
        global_add(T3_COMBINED_SOURCES ${impl_sources})
    endif()
endfunction()


function(t3_is_defined def out_var)
    get_property(hal_caps GLOBAL PROPERTY HAL_CAPS_ENABLED)

    foreach (hal_cap ${hal_caps})
        if ("${def}" STREQUAL "${hal_cap}")
            info("is_defined: ${def}")
            set(${out_var} 1 PARENT_SCOPE)
            return()
        endif()
    endforeach ()
    
    get_property(comp_defs GLOBAL PROPERTY T3_COMP_DEFS)

    foreach (comp_def ${comp_defs})
        if ("${def}" STREQUAL "${comp_def}")
            info("is_defined: ${def}")
            set(${out_var} 1 PARENT_SCOPE)
            return()
        endif()
    endforeach ()

    info("${def} is not defined")
    set(${out_var} 0 PARENT_SCOPE)
endfunction()

# "FORCE"
# "SRC_SCOPE"
# "SOURCES"
# ""
macro(t3_target_conditional_source target scope def)
    t3_parse_args(
        "FORCE"
        "SRC_SCOPE"
        "SOURCES"
        "${ARGN}"
        ""
    )

    t3_is_defined(${def} is_def)
    
    if (${is_def} EQUAL 1)
        info("targetting CONDITIONAL SOURCE: ${ARGN}")
        if (${T3_SEPARATE_LIBS} OR ${__FORCE})
            __forward_switch_arg(FORCE)
            t3_target_sources(${target} FORCE SRC_SCOPE ${__SCOPE} SOURCES ${__SOURCES})
        else()
            global_add(T3_COMBINED_SOURCES ${ARGN})
        endif()
    else()
        info("skipping CONDITIONAL SOURCE: ${ARGN}")
    endif()
endmacro()


function (t3_reqs_conditional)
t3_parse_args(
    ""
    ""
    "CAPS"
    "${ARGN}"
    "")

    set(has_all_caps TRUE)
    set(missing_caps "")
    
    if (NOT "${__CAPS}" STREQUAL "")
        foreach(cap_name ${__CAPS})
            t3_has_reqs(${cap_name})
            if (NOT ${OUT_ENABLED})
                info("skipping link_libs ${__LIBS} because req ${cap_name} is not enabled")
                list(APPEND missing_caps ${cap_name})
                set(has_all_caps FALSE)
            endif()
        endforeach()
    else()
        warn("t3_caps_conditional: no capabilities provided")
    endif()

    t3_parse_outs(TRUE "" "ENABLED" "MISSING_CAPS" "ENABLED ${has_all_caps} MISSING_CAPS ${missing_caps}")
endfunction()


# links LIBS with a target if all provided capabilities are enabled
# ""
# "LINK_SCOPE"
# "LIBS CAPS"
# "LINK_SCOPE ${def_link_scope}"
function (t3_add_opt_libs target)
    get_default_scope(${target} LINK def_link_scope)
    t3_parse_args(
        ""
        "LINK_SCOPE"
        "LIBS CAPS"
        "${ARGN}"
        "LINK_SCOPE ${def_link_scope}"
    )

    
    if (${T3_SEPARATE_LIBS} AND NOT DEFINED ${target})
        error("t3_add_opt_libs: invalid target provided: ${target}")
    elseif ("${target}" STREQUAL "")
        error("no target provided")
    else()
        t3_reqs_conditional(CAPS ${__CAPS})
        if (NOT ${OUT_ENABLED})
            info("skipping link_libs ${__LIBS} because req caps ${OUT_MISSING_CAPS} are not enabled")
        else()
            if (NOT "${__LIBS}" STREQUAL "")
                t3_mirrored_link_libraries(${target} EXTERN SCOPE ${__LINK_SCOPE} LIBS ${__LIBS})
            else()
                warn("no LIBS arg passed to add_opt_lib")
            endif()
        endif()
    endif()
    t3_parse_outs(TRUE "" "ENABLED" "" "ENABLED ${OUT_ENABLED}")
endfunction()

# adds SRC_DIRS to a target if all provided capabilities are enabled
# ""
# ""
# "SRC_DIRS CAPS"
# ""
function (t3_add_opt_src_dirs)
    t3_parse_args(
        ""
        "ROOT_DIR SRC_LIST CAP OPTION"
        "SRC_LISTS CAPS OPTIONS"
        "${ARGN}"
        ""
    )

    t3_add_opt_list(${ARGN})
    # t3_add_opt_list(
    #     ROOT_DIR ${__ROOT_DIR}
    #     SRC_DIR ${__SRC_DIR}
    #     SRC_DIRS ${__SRC_DIRS}
    #     CAP ${__CAP}
    #     CAPS "${__CAPS}"
    #     OPTION ${__OPTION}
    #     OPTIONS ${__OPTIONS}
    # )

    # t3_reqs_conditional(CAPS ${__CAPS})
    # if (NOT ${OUT_ENABLED})
    #     info("skipping src_dirs ${__SRC_DIRS} because req caps ${OUT_MISSING_CAPS} are not enabled")
    # else()
    #     if (NOT "${__SRC_DIRS}" STREQUAL "")
    #         set(${src_dirs_list} ${${src_dirs_list}} ${__SRC_DIRS} PARENT_SCOPE)
    #     else()
    #         warn("no SRC_DIRS arg passed to t3_add_opt_src_dirs")
    #     endif()
    # endif()

    t3_parse_outs(TRUE "" "ENABLED" "OPT_LIST" "ENABLED ${OUT_ENABLED} OPT_LIST ${OUT_OPT_LIST}")
    # t3_parse_outs(TRUE "" "ENABLED" "" "ENABLED ${OUT_ENABLED}")
endfunction()

# adds SRC_DIRS to a target if all provided capabilities are enabled
# ""
# ""
# "SRC_DIRS CAPS"
# ""
function (t3_add_opt_inc_dirs inc_dirs_list)
    t3_parse_args(
        ""
        ""
        "INC_DIRS CAPS"
        "${ARGN}"
        ""
    )

    t3_reqs_conditional(CAPS ${__CAPS})
    if (NOT ${OUT_ENABLED})
        info("skipping inc_dirs ${__INC_DIRS} because req caps ${OUT_MISSING_CAPS} are not enabled")
        return()
    else()
        if (NOT "${__INC_DIRS}" STREQUAL "")
            set(${inc_dirs_list} ${${inc_dirs_list}} ${__INC_DIRS} PARENT_SCOPE)
        else()
            warn("no INC_DIRS arg passed to t3_add_opt_inc_dirs")
        endif()
    endif()

    t3_parse_outs(TRUE "" "ENABLED" "" "ENABLED ${OUT_ENABLED}")
endfunction()

# adds OPTIONS to one or more lists specified by OPT_LIST (single) and/or OPT_LISTS (multiple)
# if all provided capabilities are enabled
# if no OPT_LISTS are provided, the OPTIONS are added to the OUT_OPT_LIST variable
# ""
# "CAP ROOT_DIR SRC_LIST INC_LIST LINK_LIST"
# "CAPS OPTIONS SRC_LISTS INC_LISTS LINK_LISTS"
# ""
function (t3_add_opt_list)
    t3_parse_args(
        ""
        "CAP ROOT_DIR SRC_LIST INC_LIST LINK_LIST LINK_LIB"
        "CAPS OPTIONS SRC_LISTS INC_LISTS LINK_LISTS LINK_LIBS"
        "${ARGN}"
        ""
    )

    if (NOT "${__ROOT_DIR}" STREQUAL "")
        # list(APPEND __SRC_LISTS ${__ROOT_DIR})
        list(APPEND __SRC_LISTS src_dirs)
        list(REMOVE_DUPLICATES __SRC_LISTS)
        list(APPEND __INC_LISTS inc_dirs)
        # list(APPEND __INC_LISTS ${__ROOT_DIR}/inc)
        list(REMOVE_DUPLICATES __INC_LISTS)
        set(__ROOT_DIR ${__ROOT_DIR}/)
        set(gen_base_lists TRUE)
    else()
        set(gen_base_lists FALSE)
    endif()

    if (NOT "${__LINK_LIST}" STREQUAL "")
        list(APPEND __LINK_LISTS ${__LINK_LIST})
    endif()

    if (NOT "${__LINK_LIB}" STREQUAL "")
        list(APPEND __LINK_LIBS ${__LINK_LIB})
    endif()

    if ("${__LINK_LISTS}" STREQUAL "" AND NOT "${__LINK_LIBS}" STREQUAL "")
        info("no link_list provided but link_libs provided, using defailt var 'link_libs' as link_list")
        list(APPEND __LINK_LISTS link_libs)
    endif()

    set(OUT_OPT_LIST "")

    if ("${__CAP}" STREQUAL "" AND "${__CAPS}" STREQUAL "")
        warn("no CAPS arg passed to t3_add_opt_list")
    endif()

    set(caps ${__CAPS})

    if (NOT "${__CAP}" STREQUAL "")
        list(APPEND caps ${__CAP})
    endif()

    if (NOT "${__ROOT_DIR}" STREQUAL "")
        string(REPLACE "${T3_SRC_PATH}" "/t3" src_path "${__ROOT_DIR}")
        string(REPLACE "os/" "" src_path "${src_path}")
        # TODO: this only accounts for paths within the os/ src dirs, not sure of any other
        # src dirs will use this? (i.e. lib, common, modules, ports, etc.) but if so,
        # we need to sanitize those inc paths here as well
    else()
        set(src_path "/t3/")
    endif()

    t3_reqs_conditional(CAPS ${caps})
    
    # if (NOT "${__CAPS}" STREQUAL "")
    #     t3_reqs_conditional(CAPS ${__CAPS})
    # endif()

    if (NOT ${OUT_ENABLED})
        info("skipping options ${__OPTIONS} because req caps ${OUT_MISSING_CAPS} are not enabled")
        return()
    else()
        set(opts ${__OPTIONS})
        if (NOT "${__OPTION}" STREQUAL "")
            list(APPEND opts ${__OPTION})
        endif()

        list(REMOVE_DUPLICATES opts)

        if (NOT "${opts}" STREQUAL "")
            if ("${__SRC_LIST}" STREQUAL "" AND "${__SRC_LISTS}" STREQUAL "" AND "${__INC_LIST}" STREQUAL "" AND "${__INC_LISTS}" STREQUAL "" AND "${__LINK_LIST}" STREQUAL "" AND "${__LINK_LISTS}" STREQUAL "")
                warn("t3_add_opt_list: no lists provided, creating output variable list 'OUT_OPT_LIST'")
                list(APPEND OUT_OPT_LIST ${opts})
            else()
                if (NOT "${__SRC_LIST}" STREQUAL "")
                    if (EXISTS ${__ROOT_DIR}${opt})
                        foreach (opt ${opts})
                            info("adding optional src_dir ${__ROOT_DIR}${opt} to src_list")
                            set(${__SRC_LIST} ${${__SRC_LIST}} ${__ROOT_DIR}${opt} PARENT_SCOPE)
                        endforeach()
                    else()
                        warn("t3_add_opt_list: no src dir found for ${__ROOT_DIR}${opt}")
                    endif()
                endif()

                if (NOT "${__INC_LIST}" STREQUAL "")
                    if (EXISTS ${__ROOT_DIR}inc${src_path}${opt})
                        foreach (opt ${opts})
                            info("adding optional inc_dir ${__ROOT_DIR}inc${src_path}${opt} to inc_list")
                            set(${__INC_LIST} ${${__INC_LIST}} ${__ROOT_DIR}inc${src_path}${opt} PARENT_SCOPE)
                        endforeach()
                    else()
                        warn("t3_add_opt_list: no inc dir found for ${__ROOT_DIR}inc${src_path}${opt}")
                    endif()
                endif()

                if (NOT "${__SRC_LISTS}" STREQUAL "")
                    foreach (src_list ${__SRC_LISTS})
                        foreach (opt ${opts})
                            if (EXISTS ${__ROOT_DIR}${opt})
                                info("adding optional src_dir ${__ROOT_DIR}${opt} to src_list")
                                set(${src_list} ${${src_list}} ${__ROOT_DIR}${opt} PARENT_SCOPE)
                            elseif (NOT "${src_list}" STREQUAL "src_dirs" OR NOT ${gen_base_lists})
                                warn("t3_add_opt_list: no src dir found for ${__ROOT_DIR}${opt}")
                            endif()
                        endforeach()
                    endforeach()
                endif()
            endif()
        else()
            if ("${__LINK_LISTS}" STREQUAL "")
                warn("no OPTIONS or LINK_LIB args passed to t3_add_opt_list")
            endif()
        endif()

        if (NOT "${__LINK_LISTS}" STREQUAL "")
            foreach (link_list ${__LINK_LISTS})
                foreach (link_lib ${__LINK_LIBS})
                    info("adding optional link_lib ${link_lib} to link_list ${link_list}")
                    list(APPEND ${link_list} ${link_lib})
                endforeach()
            endforeach()
        endif()
    endif()

    t3_parse_outs(TRUE "" "ENABLED" "OPT_LIST" "ENABLED ${OUT_ENABLED} OPT_LIST ${OUT_OPT_LIST}")
endfunction()