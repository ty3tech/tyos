# set(CMAKE_VERSION 3.22)
# cmake_minimum_required(VERSION ${CMAKE_VERSION})
cmake_minimum_required(VERSION ${CMAKE_VERSION})

# Allows functions to propagate output variables
cmake_policy(SET CMP0140 NEW)
cmake_policy(SET CMP0079 NEW)


if (DEFINED T3_CMAKE_PATH)
    message("TOOLCHAIN FILE LOADED")
endif()

set(IS_TOP_LEVEL_SCOPE 1)


include(${CMAKE_CURRENT_LIST_DIR}/tools/cmake/t3.cmake)

include(${T3_CMAKE_PATH}/env.cmake)
load_env_files(${CMAKE_CURRENT_LIST_DIR})

add_link_options(-Wl,--print-memory-usage)

# supposedly able to dump all preprocessor definitions, but not sure exactly how to use it
# https://www.math-linux.com/c/faq-c/faq-c-gcc-g/article/gcc-g-how-to-dump-all-preprocessor-definitions
# add_compile_options(-E -dM)

if (DEFINED ENV{LOG_LEVEL})
    message("using LOG_LEVEL from ENV: $ENV{LOG_LEVEL}")
    set_log_level($ENV{LOG_LEVEL})
else()
    message("no LOG_LEVEL defined in ENV, defaulting to ${DEFAULT_LOG_LEVEL}")
    set_log_level(${DEFAULT_LOG_LEVEL})
endif()

# set(PRINT_VARS TRUE)
set(BUILD_SHARED_LIBS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# add_compile_options(-ffile-prefix-map=${CMAKE_CURRENT_LIST_DIR}/=/)

# set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -D__FILENAME__='\"$(shtool subst ${CMAKE_SOURCE_DIR}/,,$(basename $(realpath $<)))\"'")
# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -D__FILENAME__='\"$(shtool subst ${CMAKE_SOURCE_DIR}/,,$(basename $(realpath $<)))\"'")

set(INCLUDE_MODULES "")
if ("$ENV{INCLUDE_MODULES}" STREQUAL "")
    info("INCLUDE_MODULES not set")
else()
    set(inc_mods $ENV{INCLUDE_MODULES})
    unpack(inc_mods ${inc_mods})
    foreach(inc_mod ${inc_mods})
        set(mod_path ${CMAKE_CURRENT_LIST_DIR}/${inc_mod})
        get_filename_component(mod_path ${mod_path} ABSOLUTE)
        if (EXISTS ${mod_path})
            info("loading .env from included module ${mod_path}")
            list(APPEND INCLUDE_MODULES ${mod_path})
            load_env_files(${mod_path})
        else()
            error("module not found at: ${CMAKE_CURRENT_LIST_DIR}/${inc_mod}")
        endif()
    endforeach()
    unset(inc_mod)
    unset(inc_mods)
endif()


beginsection("T3")

add_compile_options(-Wno-override-init-side-effects)

include(${T3_CMAKE_PATH}/caps.cmake)
include(${T3_CMAKE_PATH}/resx.cmake)
include(${T3_CMAKE_PATH}/target.cmake)
include(${T3_CMAKE_PATH}/configure.cmake)
include(${T3_CMAKE_PATH}/execute.cmake)
include(${T3_CMAKE_PATH}/modules.cmake)
include(${T3_CMAKE_PATH}/init.cmake)

port_invoke(pre_config_project)

info("setting up T3 project")
verbose("toolchain compiler selection:")
var(CMAKE_C_COMPILER)
var(CMAKE_CXX_COMPILER)
var(CMAKE_ASM_COMPILER)

if ("${PROJECT_NAME}" STREQUAL "")
info("creating project tyos")
    project(tyos LANGUAGES C CXX ASM)
    set(CMAKE_C_STANDARD $ENV{C_STANDARD})
    set(CMAKE_CXX_STANDARD $ENV{CXX_STANDARD})
else()
    message("project name already set: ${PROJECT_NAME}")
endif()

port_invoke(post_config_project)

info("executing python cmd: pre_config")
# py_cmd(tyos_pre_config "--port=${HAL_TARGET}")
py_cmd(pre_config "--port=${HAL_TARGET}")

# include(${T3_CMAKE_PATH}/__generated/config_defaults.generated.cmake)
include(${T3_CMAKE_PATH}/__generated/config_defaults.generated.cmake)

t3_add_subdirectory(${T3_ENV_PATH})

# string(TOUPPER $ENV{TYOS_PRESET} SYSENV_NAME)

t3_add_subdirectory(src)

var(CMAKE_C_COMPILER_ID)
var(CMAKE_CXX_COMPILER_ID)
var(CMAKE_ASM_COMPILER_ID)

# TODO: this came from pico sdk cmake, not sure if it's needed
if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
    info("adding GNU specific linker/compiler flags")
    # add_compile_options(-ffunction-sections)
    # add_compile_options(-fdata-sections)
    # add_compile_options(-fno-exceptions)
    # add_compile_options(-fno-rtti)
    # add_compile_options(-fno-unwind-tables)

    # add_link_options(-Wl,--gc-sections)
    add_compile_options(-Wall)
    add_compile_options(-Wno-maybe-uninitialized)
    add_compile_options(-Wno-missing-braces)
    add_compile_options(-Wno-unused-local-typedefs)
    
endif()



endsection()