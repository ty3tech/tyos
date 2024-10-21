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

set(T3_PATH "${CMAKE_CURRENT_LIST_DIR}")
set(T3_TOOLS_PATH "${CMAKE_CURRENT_LIST_DIR}/tools")
set(T3_PY_TOOLS_PATH "${CMAKE_CURRENT_LIST_DIR}/tools/py/gtrpal")
set(T3_CMAKE_PATH "${T3_PATH}/cmake")
set(T3_SRC_PATH "${T3_PATH}/src")
set(T3_OS_PATH "${T3_SRC_PATH}/os")
set(T3_PORTS_PATH "${T3_SRC_PATH}/ports")
set(T3_MODS_PATH "${T3_SRC_PATH}/modules")
set(T3_CONFIG_HEADER_PATH "${T3_SRC_PATH}/common/ext/t3/config.h")
set(T3_INCLUDE_EXT_PATH "${T3_SRC_PATH}/common/ext")
set(T3_ENV_PATH "${CMAKE_CURRENT_LIST_DIR}/config/env")
set(T3_EXE_LIB_NAME gtrpal)
set(T3_MAIN_PATH "${T3_OS_PATH}/main.c")
set(T3_PY_VENV_PATH "${CMAKE_CURRENT_LIST_DIR}/.venv")
set(T3_PY_BIN_PATH "${T3_PY_VENV_PATH}/bin/python")
set(APP_PATH "${T3_PATH}/..")
set(STK_PATH "/home/tye/src/stk")
set(HAL_LIB_NAME "t3_${HAL_TARGET}")

set(CREATE_HEADERS_LIB FALSE)
set(HEADERS_TRGT_SCOPE INTERFACE)
set(HEADERS_INC_SCOPE INTERFACE)
set(HEADERS_DEF_SCOPE INTERFACE)
set(HEADERS_LINK_SCOPE INTERFACE)

set(LIB_TRGT_SCOPE INTERFACE)
set(LIB_LINK_SCOPE INTERFACE)
set(LIB_INC_SCOPE INTERFACE)
set(LIB_SRC_SCOPE INTERFACE)
set(LIB_DEF_SCOPE INTERFACE)

set(EXE_TRGT_SCOPE EXE)
set(EXE_LINK_SCOPE PUBLIC)
set(EXE_INC_SCOPE PUBLIC)
set(EXE_SRC_SCOPE PRIVATE)
set(EXE_DEF_SCOPE PUBLIC)

set(T3_SEPARATE_LIBS FALSE)
set(T3_STATIC_LIB TRUE)
set(T3_OUTPUT_SRC TRUE)
set(T3_ENTRY_SRC ${T3_OS_PATH}/main.c)

set(PRINT_VARS FALSE)

if (NOT DEFINED PYTHON_EXECUTABLE)
    set(PYTHON_EXECUTABLE "/usr/bin/python3")
endif()

set(BUILD_SHARED_LIBS ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)


include(${T3_CMAKE_PATH}/init.cmake)
include(${T3_CMAKE_PATH}/__generated/config_defaults.generated.cmake)


t3_find_var(GTRPAL_DIR)
t3_find_var(GTRPAL_PRESET)


beginsection("T3")


set(T3_HAL_PATH "${T3_PORTS_PATH}/${HAL_TARGET}")

# set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fplugin=./python.so -fplugin-arg-python-script=${T3_TOOLS_PATH}/py/utils/gcc_attrs.py")

port_invoke(config_project)


log("setting up T3 project")

log("toolchain compiler selection:")
var(CMAKE_C_COMPILER)
var(CMAKE_CXX_COMPILER)
var(CMAKE_ASM_COMPILER)

project(gtrpal LANGUAGES C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

log("executing pre-config process: ${PYTHON_EXECUTABLE} ${T3_TOOLS_PATH}/py/gen_config.py")
# py_cmd(gtrpal_pre_config "--port=${HAL_TARGET}")
py_cmd(pre_config "--port=${HAL_TARGET}")


t3_add_subdirectory(${T3_ENV_PATH})

string(TOUPPER $ENV{GTRPAL_PRESET} SYSENV_NAME)

t3_add_subdirectory(src)

# TODO: this came from pico sdk cmake, not sure if it's needed
if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
    add_compile_options(-Wno-maybe-uninitialized)
endif()



endsection()