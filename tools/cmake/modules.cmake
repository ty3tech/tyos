if (NOT TARGET _t3_modules)
    add_custom_target(_t3_modules)

include(${CMAKE_CURRENT_LIST_DIR}/utils.cmake)

beginsection("T3_MODULES")

# t3_create_module
# ""
# "LIB_PREFIX MOD_NAME MOD_DIR SCOPE INC_SCOPE"
# "IMPL_SOURCES INC_DIRS LINK_LIBS"
# "LIB_PREFIX t3_module"
macro(t3_create_module)
    t3_parse_args(
        ""
        "LIB_PREFIX MOD_NAME MOD_DIR SCOPE INC_SCOPE"
        "IMPL_SOURCES INC_DIRS LINK_LIBS"
        "${ARGN}"
        "LIB_PREFIX t3_module"
    )
    # extract_name_path(lib_name lib_path ${ARGN})
    # 
    # var(lib_path)

    # t3_create_headers_lib(plug_${lib_name})
    # t3_create_impl_lib(plug_${lib_name})

    t3_add_os_reqs(
        SYS_MAIN
        SYS_MODULES
        CORE_LOG
        CORE_TIME
    )

    t3_create_lib(LIB_NAME ${__MOD_NAME} LIB_SRC_PATH ${__MOD_DIR} ${ARGV})
    var(OUT_IMPL_LIB)
    global_add(T3_MODULES ${OUT_IMPL_LIB})

    global_get(REGISTERED_MODULES_COUNT modules_count)
    if (NOT DEFINED modules_count)
        set(modules_count 0)
    endif()
    math(EXPR modules_count "${modules_count} + 1")
    global_set(REGISTERED_MODULES_COUNT ${modules_count})
    global_add(REGISTERED_MODULES_LIST ${__MOD_NAME})
    
    info("REGISTERED_MODULES_COUNT=${REGISTERED_MODULES_COUNT}")
    info("REGISTERED_MODULES_LIST=${REGISTERED_MODULES_LIST}")

    # if (EXISTS ${lib_src_path}/config)
    #     info("adding config path module ${lib_name}")
    #     t3_add_include_paths(${lib_src_path}/config)
    # else()
    #     warn("no config dir found for module ${lib_name}")
    # endif()
endmacro()


# TODO: these modules should become 'examples'
# TODO: also, this function doesn't seem to be used anywhere?
function(t3_load_module)
    t3_parse_args(
        ""
        "MOD_NAME MOD_DIR"
        ""
        "${ARGN}"
        "MOD_DIR ${CMAKE_CURRENT_LIST_DIR}"
    )

    if (NOT DEFINED __MOD_DIR)
        set(__MOD_DIR ${CMAKE_CURRENT_LIST_DIR})
        info("MOD_DIR set to ${__MOD_DIR}")
    endif()

    if (NOT DEFINED __MOD_NAME)
        get_filename_component(__MOD_NAME ${__MOD_DIR} NAME)
        info("MOD_NAME set to ${__MOD_NAME}")
    endif()

    if ("${__MOD_NAME}" STREQUAL "src")
        get_filename_component(__MOD_NAME ${__MOD_DIR}/.. NAME)
        info("MOD_NAME adjusted to ${__MOD_NAME}")
    endif()

    if (EXISTS ${__MOD_DIR}/module.c)
        info("loading module: ${__MOD_NAME} at ${__MOD_DIR}")

        if (DEFINED REGISTERED_MODULES_COUNT)
            set(pre_mod_count ${REGISTERED_MODULES_COUNT})
        else()
            set(pre_mod_count 0)
        endif()

        if (EXISTS ${__MOD_DIR}/CMakeLists.txt)
            add_subdirectory(${__MOD_DIR} $ENV{GTRPAL_DIR}/build/modules/${__MOD_NAME})
        endif()

        if (DEFINED REGISTERED_MODULES_COUNT)
            set(post_mod_count ${REGISTERED_MODULES_COUNT})
        else()
            set(post_mod_count 0)
        endif()


        if (post_mod_count GREATER pre_mod_count)
            set(module_name ${REGISTERED_MODULES_COUNT})
            info("module ${__MOD_NAME} created using ${__MOD_DIR}/CMakeLists.txt found in module src dir")
        else()
            info("no module created using CMakeLists.txt found in module src dir, using default module template")

            if (NOT DEFINED LINK_LIBS)
                # ensure at least the core modules are linked
                set(LINK_LIBS 
                    t3_hal
                    t3_core
                    t3_sys
                )
            endif()
            
            t3_create_module(MOD_NAME ${__MOD_NAME} MOD_DIR ${__MOD_DIR} IMPL_SOURCES ${IMPL_SOURCES} LINK_LIBS ${LINK_LIBS})
        endif()
        
        global_add(MODULES_ENABLED "${__MOD_NAME}=${__MOD_DIR}")

        # add_subdirectory(${__MOD_DIR} $ENV{GTRPAL_DIR}/build/modules)

        var(MODULE_CONFIG_FILE ${__MOD_DIR}/inc/t3/modules/${__MOD_NAME}/t3_config.h)
        if (EXISTS ${MODULE_CONFIG_FILE})
            # TODO: multi-module support
            info("adding MODULE_CONFIG_INCLUDE=${MODULE_CONFIG_INCLUDE}")
            # t3_add_include_paths(${MODULE_CONFIG_FILE})
            # set(MODULE_CONFIG_INCLUDE "t3/modules/${mod_name}/t3_config.h")
            # t3_add_board_specs("MODULE_CONFIG_INCLUDE=\"${MODULE_CONFIG_INCLUDE}\"")
        else()
            warn("no MODULE_CONFIG_INCLUDE t3_config.h found for module ${mod_name}")
        endif()
    else()
        error("module dir does not exist: ${mod_name}")
    endif()
endfunction()

macro(t3_load_test_module mod_name)
    t3_load_module(tests/${mod_name})
endmacro()

function(t3_include_module)
    # t3_parse_args(
    #     ""
    #     "MOD_NAME MOD_DIR"
    #     ""
    #     "${ARGN}"
    #     "MOD_DIR ${CMAKE_CURRENT_LIST_DIR}"
    # )
    # pack(args ${ARGN})
    # global_add(T3_INC_MODULES "${args}")

    global_add(T3_INC_MODULES ${ARGN})
endfunction()


endsection()


endif()