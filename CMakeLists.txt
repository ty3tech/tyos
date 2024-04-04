if (NOT TARGET _t3_marker)
    cmake_minimum_required(VERSION ${CMAKE_VERSION})

    # Allows functions to propagate output variables
    cmake_policy(SET CMP0140 NEW)
    cmake_policy(SET CMP0079 NEW)

    include(cmake/utils.cmake)
    set_log_tag("T3")

    log("setting up T3 project")
    # project(t3 C CXX ASM) # TODO: do we need a project for the t3 libs? what's the point?
    set(CMAKE_C_STANDARD 11)
    set(CMAKE_CXX_STANDARD 11)
    set(CMAKE_C_STANDARD_REQUIRED ON)
    set(CMAKE_C_EXTENSIONS ON)

    set(T3_PATH "${CMAKE_CURRENT_LIST_DIR}")
    set(T3_SRC_PATH "${T3_PATH}/src")
    set(T3_CMAKE_PATH "${T3_PATH}/cmake")
    set(T3_HAL_PATH "${T3_CMAKE_PATH}/${HAL_TARGET}")
    set(SDK_PATH "${T3_PATH}/sdk")
    set(APP_PATH "${T3_PATH}/..")
    set(STK_PATH "/home/tye/src/stk")

    set(T3_PROMOTE_COMMON_SCOPE_VARS
        T3_INCLUDE_DIRS
        T3_SDK_POST_LIST_DIRS
        T3_SDK_POST_LIST_FILES
        T3_CONFIG_HEADER_FILES
        T3_RP2040_CONFIG_HEADER_FILES
    )

    macro(t3_promote_common_scope_vars)
        set(T3_PROMOTE_COMMON_SCOPE_VARS ${T3_PROMOTE_COMMON_SCOPE_VARS} PARENT_SCOPE)
        foreach(VAR IN LISTS T3_PROMOTE_COMMON_SCOPE_VARS)
            SET(${VAR} ${${VAR}} PARENT_SCOPE)
        endforeach()
    endmacro()

    macro(t3_register_common_scope_var NAME)
        if (NOT ${NAME} IN_LIST T3_PROMOTE_COMMON_SCOPE_VARS)
            list(APPEND T3_PROMOTE_COMMON_SCOPE_VARS ${NAME})
        endif()
    endmacro()

    if (DEFINED HAL_TARGET)
        log("HAL target: ${HAL_TARGET}")
        log("importing HAL libraries...")
        include(cmake/${HAL_TARGET}/${HAL_TARGET}_init.cmake)
    else()
        error("HAL_TARGET not specified!")
    endif()

    set_log_tag("T3")
    log("importing HAL caps files")

    if (COMMAND ${HAL_TARGET}_include_hal_caps)
        # platform can define it's own routine for including caps files
        log("calling platform specific get_hal_caps")
        invoke(${HAL_TARGET}_include_hal_caps)
    else()
        # by default look for a caps file by convention
        log("looking for default hal_caps")
        t3_include_hal_caps(
            ${T3_CMAKE_PATH}/${HAL_TARGET}/${HAL_TARGET}_caps.cmake
            ${T3_CMAKE_PATH}/${HAL_TARGET}/boards/${HAL_BOARD}_caps.cmake
        )
    endif()

    if (EXISTS ${APP_PATH}/config/app_config.cmake)
        include(${APP_PATH}/config/app_config.cmake)
    else()
        warn("app_config file '${APP_PATH}/config/app_config.cmake' does not exist")
    endif()

    t3_add_subdirectory(lib)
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

    t3_promote_common_scope_vars()
endif()