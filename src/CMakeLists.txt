beginsection("T3_SRC")


function (t3_get_port_caps) 
    info("importing HAL caps files")
    port_invoke(include_hal_caps)

    if (NOT ${OUT_INVOKE_SUCCESS})
        # if not specified, by default look for a caps file by convention
        info("looking for default hal_caps")

        # caps files are self-cascading, meaning each higher level caps should include it's
        # base caps file(s), which can include it's base file(s), etc.
        # e.g. esp32_s3_wroom_1_N16R8 -> esp32_s3_wroom_1 -> esp32_s3_wroom -> esp32_s3 -> esp32

        # therefore, we first look for the highest level caps file and let it cascade down
        # default to the HAL_TARGET name if no other caps are found

        # TODO: should we break down part number and look upwards for a caps file from here?
        # i.e. esp32_s3_wroom_1_N16R8, esp32_s3_wroom_1, esp32_s3_wroom, esp32_s3, esp32...
        if (EXISTS ${CMAKE_CURRENT_LIST_DIR}/ports/${HAL_TARGET}/caps/${HAL_BOARD}.cmake)
            t3_include_hal_caps(${CMAKE_CURRENT_LIST_DIR}/ports/${HAL_TARGET}/caps/${HAL_BOARD}.cmake)
        elseif (EXISTS ${CMAKE_CURRENT_LIST_DIR}/ports/${HAL_TARGET}/caps/${HAL_TARGET}.cmake)
            t3_include_hal_caps(${CMAKE_CURRENT_LIST_DIR}/ports/${HAL_TARGET}/caps/${HAL_TARGET}.cmake)
        else()
            error("no hal_caps found for ${HAL_TARGET}")
        endif()
    endif()
endfunction()


t3_find_var(DEBUG)
t3_add_defs("DEBUG=${DEBUG}")
t3_add_defs("SYSENV=SYSENV_${SYSENV_NAME}")


t3_add_board_specs("HAL_BOARD=\"${HAL_BOARD}\"")
string(TOUPPER ${HAL_BOARD} hal_board_upper)
t3_add_defs(${hal_board_upper})


# need to load in port capabilities before loading any other modules since
# they may depend on them


t3_get_port_caps()

# now that we have loaded our port and its caps, we can load the build reqs to 
# ensure all requirements are satisfied
include(${T3_CMAKE_PATH}/__generated/reqs.generated.cmake)


info("importing MOD caps/resx files")
foreach(inc_mod ${INCLUDE_MODULES})
    if (EXISTS ${inc_mod})
        if (EXISTS ${inc_mod}/caps.cmake)
            info("loading caps from included module ${inc_mod}")
            include(${inc_mod}/caps.cmake)
        else()
            error("no caps file found in included module ${inc_mod}")
        endif()

        if (EXISTS ${inc_mod}/resx.cmake)
            info("loading resx from included module ${inc_mod}")
            include(${inc_mod}/resx.cmake)
        else()
            info("no resx file found in included module ${inc_mod}")
        endif()
    else()
        error("module not found at: ${CMAKE_CURRENT_LIST_DIR}/${inc_mod}")
    endif()
endforeach()


t3_add_subdirectory(common)
t3_add_subdirectory(lib)
# t3_add_subdirectory(modules)


# LOAD MODULES
# global_read(inc_modules T3_INC_MODULES)
# if (NOT "$ENV{INCLUDE_MODULES}" STREQUAL "")
#     list(APPEND inc_modules $ENV{INCLUDE_MODULES})
# endif()

# foreach (args ${inc_modules})
#     unpack(mod_args ${args})
#     info("loading included module ${args}")
#     get_filename_component(mod_name ${mod_args} NAME)
#     add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/../${mod_args} ${CMAKE_BINARY_DIR}/modules/${mod_name})
#     # t3_load_module(${mod_args})
# endforeach()

foreach(inc_mod ${INCLUDE_MODULES})
    if (EXISTS ${inc_mod})
        info("loading .env from included module ${inc_mod}")
        get_filename_component(mod_name ${inc_mod} NAME)
        add_subdirectory(${inc_mod} ${CMAKE_BINARY_DIR}/modules/${mod_name})
    else()
        error("module not found at: ${CMAKE_CURRENT_LIST_DIR}/${inc_mod}")
    endif()
endforeach()

# LOAD MODULES


t3_add_subdirectory(os)

# # if we're building a single binary, create the executable target before 
# # importing the port and toolchain
# if (NOT ${T3_SEPARATE_LIBS})
#     port_invoke(pre_config_exe ${T3_EXE_LIB_NAME})
#     port_or_t3_invoke(add_os_executable ${T3_EXE_LIB_NAME} ${T3_MAIN_FILE})
# endif()

port_invoke(init_toolchain)

macro (__t3_add_exe)
    port_invoke(pre_config_exe ${T3_EXE_LIB_NAME})
    port_or_t3_invoke(add_os_executable ${T3_EXE_LIB_NAME} ${T3_MAIN_FILE})
    port_invoke(post_config_exe ${T3_EXE_LIB_NAME})
endmacro()

if (${T3_ADD_EXE_BEFORE_PORT})
    __t3_add_exe()
endif()

t3_add_subdirectory(ports)

if (COMMAND t3_add_env_files)
    t3_add_env_files()
endif()

global_get(REGISTERED_MODULES_COUNT module_count)
t3_add_def(REGISTERED_MODULES_COUNT ${module_count})
info("REGISTERED_MODULES_COUNT=${module_count}")

# # if we're building separate binaries, create the executable target last 
# if (${T3_SEPARATE_LIBS})
#     port_invoke(pre_config_exe ${T3_EXE_LIB_NAME})
#     port_or_t3_invoke(add_os_executable ${T3_EXE_LIB_NAME} ${T3_MAIN_FILE})
# endif()

if (NOT ${T3_ADD_EXE_BEFORE_PORT})
    __t3_add_exe()
endif()

global_read(comp_flags T3_COMP_FLAGS)
foreach (comp_flag ${comp_flags})
    info("adding comp_flag: ${comp_flag}")    
    # set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${comp_flag}")
    add_compile_options(${comp_flag})
endforeach ()
# add_compile_options(${comp_flags})

global_read(link_flags T3_LINK_FLAGS)
foreach (link_flag ${link_flags})
    info("adding link_flag: ${link_flag}")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} ${link_flag}")
    add_link_options(${link_flag})
endforeach()
# add_link_options(${link_flags})

t3_configure_all()

# info("GENERATING CONFIG_BUILD: ${T3_SRC_PATH}/common/inc/t3_config_generated.h")
# var(CFG_USR_IMPL_HASHTABLE)
# configure_file(${T3_CMAKE_PATH}/__generated/config.generated.cmake ${T3_SRC_PATH}/common/inc/t3_config_generated.h)

pack(modules ${INCLUDE_MODULES})
# global_read(modules MODULES_ENABLED)
global_read(caps CAPS)
global_read(resx RESX_INC)
global_read(specs T3_BOARD_SPECS)
global_read(comp_defs T3_COMP_DEFS)
global_read(inc_dirs T3_INCLUDE_PATHS)
global_read(sources T3_COMBINED_SOURCES)

if (${T3_OUTPUT_SRC})
    info("outputting source file list to ${CMAKE_BINARY_DIR}/${T3_EXE_LIB_NAME}...")
    file(WRITE ${CMAKE_BINARY_DIR}/${T3_EXE_LIB_NAME}.src "${sources}")
    file(WRITE ${CMAKE_BINARY_DIR}/${T3_EXE_LIB_NAME}.inc "${inc_dirs}")
    file(WRITE ${CMAKE_BINARY_DIR}/${T3_EXE_LIB_NAME}.specs "${specs}")
    file(WRITE ${CMAKE_BINARY_DIR}/${T3_EXE_LIB_NAME}.caps "${caps}")
    file(WRITE ${CMAKE_BINARY_DIR}/${T3_EXE_LIB_NAME}.resx "${caps}")
    file(WRITE ${CMAKE_BINARY_DIR}/${T3_EXE_LIB_NAME}.defs "${comp_defs}")
endif()

string(JOIN "," modules ${modules})
string(JOIN "," caps ${caps})
string(JOIN "," resx ${resx})
string(JOIN "," specs ${specs})
string(JOIN "," inc_dirs ${inc_dirs})


info("RUNNING POST_CONFIG SCRIPT with args: --modules=${modules} --port=${HAL_TARGET} --board=${HAL_BOARD} --caps=${caps} --resx=${resx}")
py_cli(post_config "--modules=${modules}" "--port=${HAL_TARGET}" "--board=${HAL_BOARD}" "--caps=${caps}" "--resx=${resx}" "--specs=${specs}")

py_cmd(pre_build "--port=${HAL_TARGET}")

port_or_t3_invoke(build_exe ${T3_EXE_LIB_NAME})

py_cmd(post_build "--port=${HAL_TARGET}")

port_invoke(post_build)


endsection()
