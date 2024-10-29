beginsection("T3_SRC")


t3_find_var(DEBUG)
t3_add_defs("DEBUG=${DEBUG}")
t3_add_defs("SYSENV=SYSENV_${SYSENV_NAME}")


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

t3_add_board_specs(REGISTERED_MODULES_COUNT ${REGISTERED_MODULES_COUNT})
log("REGISTERED_MODULES_COUNT=${REGISTERED_MODULES_COUNT}")

port_invoke(config_exe ${T3_EXE_LIB_NAME})

port_or_t3_invoke(add_os_executable ${T3_EXE_LIB_NAME} ${T3_MAIN_FILE})

t3_configure_all()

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

py_cmd(pre_build --port="${HAL_TARGET}")

port_or_t3_invoke(build_exe ${T3_EXE_LIB_NAME})

py_cmd(post_build "--port=${HAL_TARGET}")

port_invoke(post_build)


endsection()
