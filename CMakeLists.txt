if (NOT TARGET _t3_marker)
    cmake_minimum_required(VERSION ${CMAKE_VERSION})
    # Allows functions to propagate output variables
    cmake_policy(SET CMP0140 NEW)
    cmake_policy(SET CMP0079 NEW)

    if (NOT DEFINED HAL_TARGET)
        error("HAL_TARGET not specified!")
    endif()

    set(T3_PATH "${CMAKE_CURRENT_LIST_DIR}")
    set(T3_CMAKE_PATH "${T3_PATH}/cmake")
    set(T3_SRC_PATH "${T3_PATH}/src")
    set(T3_PORTS_PATH "${T3_SRC_PATH}/ports")
    set(T3_HAL_PATH "${T3_PORTS_PATH}/${HAL_TARGET}")
    set(APP_PATH "${T3_PATH}/..")
    set(STK_PATH "/home/tye/src/stk")

    include(${T3_CMAKE_PATH}/utils.cmake)
    begin_section("T3")

    log("setting up T3 project")


    set(APP_CONFIG_FILE ${APP_PATH}/config/app_config.cmake)

    if (EXISTS APP_CONFIG_FILE)
        log("importing app_config file ")
        include(APP_CONFIG_FILE)
    else()
        warn("app_config file '${APP_PATH}/config/app_config.cmake' does not exist")
    endif()

    set(HAL_INIT_PATH ${T3_CMAKE_PATH}/${HAL_TARGET}/${HAL_TARGET}_init.cmake)
    include(${HAL_INIT_PATH} OPTIONAL)
    
    t3_add_subdirectory(src)

    # TODO: verify that these should always be included...
    # add_compile_options(-Wall
    #         -Wno-format          # int != int32_t as far as the compiler is concerned because gcc has int32_t as long int
    #         -Wno-unused-function # we have some for the docs that aren't called
    #         -Wno-psabi
    #         )
    if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
        add_compile_options(-Wno-maybe-uninitialized)
    endif()

    end_section()
endif()