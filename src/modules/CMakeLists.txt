beginsection("T3_MODULES")

t3_find_var(MODULES_ENABLED)

# include(FetchContent)

# FetchContent_Declare(
#     yaml-cpp
#     GIT_REPOSITORY https://github.com/jbeder/yaml-cpp.git
#     GIT_TAG 0.8.0 # Can be a tag (yaml-cpp-x.x.x), a commit hash, or a branch name (master)
# )
# FetchContent_MakeAvailable(yaml-cpp)

# include($ENV{GTRPA_DIR}/src/lib/yaml-cpp/yaml-cpp-config.h)

macro(t3_create_module)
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

    t3_create_lib(LIB_PREFIX t3_module ${ARGV})
    var(OUT_IMPL_LIB)
    global_add(T3_MODULES ${OUT_IMPL_LIB})

    t3_register_common_scope_vars(REGISTERED_MODULES_COUNT)

    if (DEFINED REGISTERED_MODULES_COUNT)
        math(EXPR REGISTERED_MODULES_COUNT "${REGISTERED_MODULES_COUNT} + 1")
    else()
        set(REGISTERED_MODULES_COUNT 1)
    endif()
    log("REGISTERED_MODULES_COUNT=${REGISTERED_MODULES_COUNT}")

    # if (EXISTS ${lib_src_path}/config)
    #     log("adding config path module ${lib_name}")
    #     t3_add_include_paths(${lib_src_path}/config)
    # else()
    #     warn("no config dir found for module ${lib_name}")
    # endif()
endmacro()


macro(t3_load_module mod_name)
    if (EXISTS ${T3_MODS_PATH}/${mod_name})
        log("loading module: ${mod_name} at ${T3_MODS_PATH}/${mod_name}")
        global_add(MODULES_ENABLED ${mod_name})
        add_subdirectory(${T3_MODS_PATH}/${mod_name})

        var(MODULE_CONFIG_FILE ${T3_MODS_PATH}/${mod_name}/inc/t3/modules/${mod_name}/config.h)
        if (EXISTS ${MODULE_CONFIG_FILE})
            # TODO: multi-module support
            log("adding MODULE_CONFIG_INCLUDE=${MODULE_CONFIG_INCLUDE}")
            # t3_add_include_paths(${MODULE_CONFIG_FILE})
            # set(MODULE_CONFIG_INCLUDE "t3/modules/${mod_name}/config.h")
            # t3_add_board_specs("MODULE_CONFIG_INCLUDE=\"${MODULE_CONFIG_INCLUDE}\"")
        else()
            warn("no MODULE_CONFIG_INCLUDE config.h found for module ${mod_name}")
        endif()
    else()
        error("module dir does not exist: ${mod_name}")
    endif()
endmacro()

macro(t3_load_test_module mod_name)
    t3_load_module(tests/${mod_name})
endmacro()


if (NOT DEFINED T3_ACTIVE_ENV_PATH)
    log("no T3_ACTIVE_ENV_PATH defined, looking for global MODULES_ENABLED")
    if (DEFINED MODULES_ENABLED)
        log("found global MODULES_ENABLED: %${MODULES_ENABLED}")
        foreach(module ${MODULES_ENABLED})
            t3_load_module(${module})
        endforeach()
    else()
        error("no modules defined")
    endif()
else()
    log("T3_ACTIVE_ENV_PATH is defined: ${T3_ACTIVE_ENV_PATH}. deferring to module loading from env.")
endif()

t3_register_common_scope_vars(REGISTERED_MODULES_COUNT)

endsection()