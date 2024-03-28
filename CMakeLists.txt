if (NOT TARGET _t3_marker)
cmake_minimum_required(VERSION 3.13)

# Allows functions to propagate output variables
cmake_policy(SET CMP0140 NEW)

include(cmake/utils.cmake)
set_log_tag("T3")

if (DEFINED HAL_TARGET)
    log("HAL target: $ENV{HAL_TARGET}")
    log("importing HAL libraries...")
    include(cmake/${HAL_TARGET}/${HAL_TARGET}_init.cmake)
    # if(EXISTS cmake/${HAL_TARGET}/${HAL_TARGET}_init.cmake)
    # else()
    #     message(FATAL_ERROR "HAL_TARGET ${HAL_TARGET} does not contain: ${CMAKE_CURRENT_LIST_DIR}/cmake/${HAL_TARGET}/${HAL_TARGET}_init.cmake")
    # endif()
    # if (ENV{HAL_TARGET} STREQUAL "pico")
    #     # Pull in SDK (must be before project)
    #     log("including pico_sdk")
    #     include(cmake/pico/pico_sdk_import.cmake)

    #     # TODO: make optional
    #     log("including pico_extras")
    #     include(cmake/pico/pico_extras_import_optional.cmake)

    #     include(cmake/pico/pico_hal.cmake)

    #     if (PICO_SDK_VERSION_STRING VERSION_LESS "1.3.0")
    #         log(FATAL_ERROR "Raspberry Pi Pico SDK version 1.3.0 (or later) required. Your version is ${PICO_SDK_VERSION_STRING}")
    #     endif()
    # elseif("$ENV{HAL_TARGET}" STREQUAL "avr")
    #     log("HAL target set to avr")
    #     include(cmake/avr/avr_hal.cmake)
    # else()
    #     log("ERROR: HAL_TARGET did not match any known platforms!")
    # endif()
else()
    message(FATAL_ERROR "ERROR: HAL_TARGET not specified!")
endif()

set_log_tag("T3")

log("setting up T3 project")
# project(t3 C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_BUILD_TYPE "Debug")


set(ENV{T3_SRC_DIR} "${CMAKE_CURRENT_LIST_DIR}/src")
set(ENV{STK_PATH} "/home/tye/src/stk")


# if (HAL_TARGET EQUAL "pico")
# set(PICO_DEOPTIMIZED_DEBUG 1)
# log("initializing pico SDK")
# pico_sdk_init()
# endif()

# log("importing STK")
# include(${CMAKE_CURRENT_LIST_DIR}/cmake/stk_import.cmake)


include(cmake/${HAL_TARGET}/${HAL_TARGET}_caps.cmake)
include(../config/config.cmake)

t3_add_subdirectory(lib)
t3_add_subdirectory(src)

add_compile_options(-Wall
        -Wno-format          # int != int32_t as far as the compiler is concerned because gcc has int32_t as long int
        -Wno-unused-function # we have some for the docs that aren't called
        -Wno-psabi
        )
if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
    add_compile_options(-Wno-maybe-uninitialized)
endif()
endif()