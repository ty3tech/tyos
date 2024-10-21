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

port_invoke(init_toolchain)

t3_add_subdirectory(ports)

if (COMMAND t3_add_env_files)
    t3_add_env_files()
endif()

port_invoke(config_exe ${T3_EXE_LIB_NAME})

port_or_t3_invoke(add_os_executable ${T3_EXE_LIB_NAME} ${T3_OS_PATH}/main.c)
# t3_add_os_executable(${T3_EXE_LIB_NAME}
#     ${T3_OS_PATH}/main.c
# )

# log("linking exe to port lib: ${HAL_LIB_NAME}")

# port_or_t3_invoke(target_link_libraries ${T3_EXE_LIB_NAME}
#     SCOPE ${EXE_LINK_SCOPE}
#     LIBS
#     t3_common
#     t3_hal
#     ${HAL_LIB_NAME}
#     t3_core
#     t3_io
#     t3_sys
#     t3_ic
# )


t3_configure_all()

# if (${T3_SEPARATE_LIBS})
#     t3_configure_all()
# else()
#     t3_configure_target(${T3_EXE_LIB_NAME})
# endif()

log("GENERATING CONFIG_BUILD: ${T3_SRC_PATH}/common/inc/config_generated.h")
var(CFG_USR_IMPL_HASHTABLE)
configure_file(${T3_CMAKE_PATH}/__generated/config.generated.cmake ${T3_SRC_PATH}/common/inc/config_generated.h)

global_read(modules MODULES_ENABLED)
global_read(caps CAPS)
global_read(specs T3_BOARD_SPECS)
global_read(comp_defs T3_COMP_DEFS)
global_read(inc_dirs T3_INCLUDE_PATHS)
global_read(sources T3_COMBINED_SOURCES)

if (${T3_OUTPUT_SRC})
    log("outputting source file list to ${CMAKE_BINARY_DIR}/${T3_EXE_LIB_NAME}...")
    file(WRITE ${CMAKE_BINARY_DIR}/${T3_EXE_LIB_NAME}.src "${sources}")
    file(WRITE ${CMAKE_BINARY_DIR}/${T3_EXE_LIB_NAME}.inc "${inc_dirs}")
    file(WRITE ${CMAKE_BINARY_DIR}/${T3_EXE_LIB_NAME}.specs "${specs}")
    file(WRITE ${CMAKE_BINARY_DIR}/${T3_EXE_LIB_NAME}.caps "${caps}")
    file(WRITE ${CMAKE_BINARY_DIR}/${T3_EXE_LIB_NAME}.defs "${comp_defs}")
endif()

string(JOIN "," modules ${modules})
string(JOIN "," caps ${caps})
string(JOIN "," specs ${specs})
string(JOIN "," inc_dirs ${inc_dirs})


log("RUNNING POST_CONFIG SCRIPT with args: modules=${modules} port=${HAL_TARGET} caps=${caps}")
py_cmd(post_config "--modules=${modules}" "--port=${HAL_TARGET}" "--caps=${caps}" "--specs=${specs}")

# py_cmd(pre_build --inc_dirs="${inc_dirs}" --port="${HAL_TARGET}")
py_cmd(pre_build --port="${HAL_TARGET}")

port_or_t3_invoke(build_exe ${T3_EXE_LIB_NAME})

py_cmd(post_build "--port=${HAL_TARGET}")
# add_custom_command(TARGET gtrpal POST_BUILD
#     COMMAND python3 ${T3_TOOLS_PATH}/py/post_build.py
#     COMMENT "RUNNING POST_BUILD SCRIPT"
# )

port_invoke(post_build)


endsection()
