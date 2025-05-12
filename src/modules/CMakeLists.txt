beginsection("T3_MODULES")

# t3_find_var(MODULES_ENABLED)

# include(FetchContent)

# FetchContent_Declare(
#     yaml-cpp
#     GIT_REPOSITORY https://github.com/jbeder/yaml-cpp.git
#     GIT_TAG 0.8.0 # Can be a tag (yaml-cpp-x.x.x), a commit hash, or a branch name (master)
# )
# FetchContent_MakeAvailable(yaml-cpp)

# include($ENV{GTRPA_DIR}/src/lib/yaml-cpp/yaml-cpp-config.h)





if (NOT DEFINED T3_ACTIVE_ENV_PATH)
    info("no T3_ACTIVE_ENV_PATH defined, looking for global MODULES_ENABLED")
    if (DEFINED MODULES_ENABLED)
        info("found global MODULES_ENABLED: %${MODULES_ENABLED}")
        foreach(module ${MODULES_ENABLED})
            t3_load_module(${module})
        endforeach()
    else()
        error("no modules defined")
    endif()
else()
    info("T3_ACTIVE_ENV_PATH is defined: ${T3_ACTIVE_ENV_PATH}. deferring to module loading from env.")
endif()

t3_register_common_scope_vars(REGISTERED_MODULES_COUNT)

endsection()