if (NOT TARGET _t3_marker)
    cmake_minimum_required(VERSION ${CMAKE_VERSION})
    
    # Allows functions to propagate output variables
    cmake_policy(SET CMP0140 NEW)
    cmake_policy(SET CMP0079 NEW)

    # add_subdirectory(src)
    # return()

    if (DEFINED T3_CMAKE_PATH)
        message("TOOLCHAIN FILE LOADED")
    endif()

    set(T3_PATH "${CMAKE_CURRENT_LIST_DIR}")
    set(T3_TOOLS_PATH "${CMAKE_CURRENT_LIST_DIR}/tools")
    set(T3_CMAKE_PATH "${T3_PATH}/cmake")
    set(T3_SRC_PATH "${T3_PATH}/src")
    set(T3_PORTS_PATH "${T3_SRC_PATH}/ports")
    set(APP_PATH "${T3_PATH}/..")
    set(STK_PATH "/home/tye/src/stk")

    set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

    
    include(${T3_CMAKE_PATH}/init.cmake)

    # dump_env_vars()

    t3_find_var(GTRPAL_DIR)
    t3_find_var(GTRPAL_PRESET)

    # if (NOT DEFINED ENV{GTRPAL_DIR})
    #     if (DEFINED GTRPAL_DIR)
    #         set(ENV{GTRPAL_DIR} ${GTRPAL_DIR})
    #     else()
    #         error("GTRPAL_DIR not defined")
    #     endif()
    # endif()

    # if (NOT DEFINED ENV{GTRPAL_PRESET})
    #     if (DEFINED GTRPAL_PRESET)
    #         set(ENV{GTRPAL_PRESET} ${GTRPAL_PRESET})
    #     else()
    #         error("GTRPAL_PRESET not defined")
    #     endif()
    # endif()


    # dump_env_vars()
    # dump_scope_variables()
    
    beginsection("T3")

    # if (NOT DEFINED HAL_TARGET)
    #     error("HAL_TARGET not specified!")
    # endif()

    set(T3_HAL_PATH "${T3_PORTS_PATH}/${HAL_TARGET}")

    SET(CMAKE_EXE_LINKER_FLAGS_INIT "-Wl,-gc-sections,--print-memory-usage -T ${LINKER_SCRIPT}")

    log("setting up T3 project")
    project(gtrpal LANGUAGES C CXX ASM)
    set(CMAKE_C_STANDARD 11)
    set(CMAKE_CXX_STANDARD 17)

    # set(APP_CONFIG_FILE ${APP_PATH}/config/app_config.cmake)

    # if (EXISTS APP_CONFIG_FILE)
    #     log("importing app_config file ")
    #     include(APP_CONFIG_FILE)
    # else()
    #     warn("app_config file '${APP_PATH}/config/app_config.cmake' does not exist")
    # endif()

    # set(HAL_INIT_PATH ${T3_CMAKE_PATH}/${HAL_TARGET}/${HAL_TARGET}_init.cmake)
    # include(${HAL_INIT_PATH} OPTIONAL)
    
    t3_add_subdirectory(src)
    t3_add_subdirectory(test)

    # TODO: verify that these should always be included...
    # add_compile_options(-Wall
    #         -Wno-format          # int != int32_t as far as the compiler is concerned because gcc has int32_t as long int
    #         -Wno-unused-function # we have some for the docs that aren't called
    #         -Wno-psabi
    #         )
    if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
        add_compile_options(-Wno-maybe-uninitialized)
    endif()

    log("BEFORE CONFIGURE:")
    log("TARGET_FLAGS: ${TARGET_FLAGS}")
    log("CMAKE_C_FLAGS: ${CMAKE_C_FLAGS}")
    log("CMAKE_C_LINK_FLAGS: ${CMAKE_C_LINK_FLAGS}")
    log("CMAKE_CXX_LINK_FLAGS: ${CMAKE_CXX_LINK_FLAGS}")


    endsection()
endif()