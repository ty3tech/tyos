# add_subdirectory(example)
# return()

beginsection("T3_SRC")



include(target.cmake)
include(configure.cmake)
include(execute.cmake)


t3_add_defs("DEBUG=1")


string(TOUPPER $ENV{GTRPAL_PRESET} SYSENV_NAME)
t3_add_defs("SYSENV=SYSENV_${SYSENV_NAME}")
var(SYSENV_NAME)

t3_add_include_paths(${CMAKE_CURRENT_LIST_DIR})

set(HAL_LIB_NAME "t3_${HAL_TARGET}")
t3_add_board_specs("HAL_SYS_INCLUDE=\"t3/${HAL_TARGET}/sys.h\"")
t3_add_board_specs("PORT_CONFIG_INCLUDE=\"t3/${HAL_TARGET}/config.h\"")
t3_add_board_specs("HAL_BOARD=\"${HAL_BOARD}\"")
string(TOUPPER ${HAL_BOARD} hal_board_upper)
t3_add_defs(${hal_board_upper})


t3_add_subdirectory(common)
t3_add_subdirectory(lib)
t3_add_subdirectory(os)
t3_add_subdirectory(modules)

if (COMMAND t3_init_toolchain)
    t3_init_toolchain()
endif()



# target_include_directories(gtrpal PRIVATE ${CMAKE_CURRENT_LIST_DIR})



t3_add_subdirectory(ports)

if (COMMAND ${HAL_TARGET}_config_exe)
    log("calling platform specific config_exe")
    invoke(${HAL_TARGET}_config_exe gtrpal)
endif()
# try_exec("port_config_exe" gtrpal)



# global_read(plugins T3_MODULES)
# add_custom_command(TARGET gtrpal PRE_BUILD
#     COMMAND ${PYTHON_EXECUTABLE} ${T3_TOOLS_PATH}/py/gen_plugins.py out_dir="${CMAKE_CURRENT_LIST_DIR}" plugins="${plugins}"
#     ARGS 
#     BYPRODUCTS plugins.c
#     COMMENT "generating plugins bootstrap file"
# )


t3_add_env_files()

t3_configure_all()

log("GENERATING CONFIG_BUILD: ${T3_SRC_PATH}/common/inc/config_generated.h")
var(CFG_USR_IMPL_HASHTABLE)
configure_file(${T3_CMAKE_PATH}/config.generated.cmake ${T3_SRC_PATH}/common/inc/config_generated.h)

get_property(modules GLOBAL PROPERTY T3_MODULES)

log("RUNNING POST_CONFIG SCRIPT with args: modules=${modules} port=${HAL_TARGET}")
execute_process(
    WORKING_DIRECTORY ${T3_TOOLS_PATH}/py
    COMMAND ${PYTHON_EXECUTABLE} ${T3_TOOLS_PATH}/py/post_config.py
        modules=${modules} port=${HAL_TARGET}
    COMMENT "RUNNING POST_CONFIG SCRIPT"
)

endsection()
