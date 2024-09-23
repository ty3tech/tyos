if (NOT TARGET _t3_marker)
    cmake_minimum_required(VERSION ${CMAKE_VERSION})
    
    # Allows functions to propagate output variables
    cmake_policy(SET CMP0140 NEW)
    cmake_policy(SET CMP0079 NEW)


    if (DEFINED T3_CMAKE_PATH)
        message("TOOLCHAIN FILE LOADED")
    endif()

    set(T3_PATH "${CMAKE_CURRENT_LIST_DIR}")
    set(T3_TOOLS_PATH "${CMAKE_CURRENT_LIST_DIR}/tools")
    set(T3_CMAKE_PATH "${T3_PATH}/cmake")
    set(T3_SRC_PATH "${T3_PATH}/src")
    set(T3_PORTS_PATH "${T3_SRC_PATH}/ports")
    set(T3_MODS_PATH "${T3_SRC_PATH}/modules")
    set(T3_CONFIG_HEADER_PATH "${T3_SRC_PATH}/common/ext/t3/config.h")
    set(T3_INCLUDE_EXT_PATH "${T3_SRC_PATH}/common/ext")
    set(T3_ENV_PATH "${CMAKE_CURRENT_LIST_DIR}/config/env")
    set(T3_EXE_LIB_NAME gtrpal)
    set(APP_PATH "${T3_PATH}/..")
    set(STK_PATH "/home/tye/src/stk")

    if (NOT DEFINED PYTHON_EXECUTABLE)
        set(PYTHON_EXECUTABLE "/usr/bin/python3")
    endif()


    set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

    
    include(${T3_CMAKE_PATH}/init.cmake)
    include(${T3_CMAKE_PATH}/config_defaults.generated.cmake)

    # dump_env_vars()

    t3_find_var(GTRPAL_DIR)
    t3_find_var(GTRPAL_PRESET)

    # dump_env_vars()
    # dump_scope_variables()
    
    beginsection("T3")


    set(T3_HAL_PATH "${T3_PORTS_PATH}/${HAL_TARGET}")

    # set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fplugin=./python.so -fplugin-arg-python-script=${T3_TOOLS_PATH}/py/utils/gcc_attrs.py")
    
    log("setting up T3 project")
    project(gtrpal LANGUAGES C CXX ASM)
    set(CMAKE_C_STANDARD 11)
    set(CMAKE_CXX_STANDARD 17)

    log("executing pre-build process: ${PYTHON_EXECUTABLE} ${T3_TOOLS_PATH}/py/gen_config.py")

    execute_process(
        WORKING_DIRECTORY ${T3_TOOLS_PATH}/py
        COMMAND ${PYTHON_EXECUTABLE} ${T3_TOOLS_PATH}/py/pre_build.py
        COMMENT "RUNNING PRE_BUILD SCRIPT"
    )

    t3_add_subdirectory(${T3_ENV_PATH})
    var(T3_CONFIGURE_ENV)
    var(T3_ACTIVE_ENV_PATH)
    t3_add_subdirectory(src)
    # t3_add_subdirectory(test)

    # TODO: this came from pico sdk cmake, not sure if it's needed
    if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
        add_compile_options(-Wno-maybe-uninitialized)
    endif()



    endsection()
endif()