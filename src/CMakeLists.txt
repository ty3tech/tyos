# add_subdirectory(example)
# return()

beginsection("T3_SRC")



include(target.cmake)
include(configure.cmake)
include(execute.cmake)

t3_find_var(DEBUG)
t3_add_defs("DEBUG=${DEBUG}")


t3_add_defs("SYSENV=SYSENV_${SYSENV_NAME}")


# t3_add_include_paths(${CMAKE_CURRENT_LIST_DIR})


# try_invoke(${HAL_TARGET}_config_project)


# t3_add_board_specs("HAL_SYS_INCLUDE=\"t3/${HAL_TARGET}/sys.h\"")
# t3_add_board_specs("PORT_CONFIG_INCLUDE=\"t3/${HAL_TARGET}/config.h\"")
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

# port_invoke(config_exe ${T3_EXE_LIB_NAME})

# if (COMMAND ${HAL_TARGET}_config_exe)
#     log("calling platform specific config_exe")
#     invoke(${HAL_TARGET}_config_exe ${T3_EXE_LIB_NAME})
# endif()
# try_invoke("port_config_exe" gtrpal)



# # create main executable
# t3_add_os_executable(${T3_EXE_LIB_NAME}
#     ${CMAKE_CURRENT_LIST_DIR}/os/main.c
# )

# log("linking exe to port lib: ${HAL_LIB_NAME}")

# t3_target_link_libraries(${T3_EXE_LIB_NAME}
#     t3_common
#     t3_hal
#     ${HAL_LIB_NAME}
#     t3_core
#     t3_io
#     t3_sys
#     t3_ic
# )


# if (COMMAND t3_add_env_files)
#     t3_add_env_files()
# endif()

# t3_configure_all()

# log("GENERATING CONFIG_BUILD: ${T3_SRC_PATH}/common/inc/config_generated.h")
# var(CFG_USR_IMPL_HASHTABLE)
# configure_file(${T3_CMAKE_PATH}/__generated/config.generated.cmake ${T3_SRC_PATH}/common/inc/config_generated.h)


# if (COMMAND ${HAL_TARGET}_build_exe)
#     log("calling platform specific build_exe")
#     invoke(${HAL_TARGET}_build_exe gtrpal)
# endif()


# global_read(modules MODULES_ENABLED)


# log("RUNNING POST_CONFIG SCRIPT with args: modules=${modules} port=${HAL_TARGET}")
# run_py(${T3_TOOLS_PATH}/py/post_config.py "modules=${modules}" "port=${HAL_TARGET}")


endsection()
