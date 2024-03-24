cmake_minimum_required(VERSION 3.12)

# Allows functions to propagate output variables
cmake_policy(SET CMP0140 NEW)

include(cmake/utils.cmake)
set_log_tag("T3")

# Pull in SDK (must be before project)
log("including pico_sdk")
include(pico_sdk_import.cmake)

log("including pico_extras")
include(pico_extras_import_optional.cmake)


project(t3 C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)


set(ENV{T3_SRC_DIR} "${CMAKE_CURRENT_LIST_DIR}/src")
set(ENV{STK_PATH} "/home/tye/src/stk")

# set(DPICO_BOARD "pico")
# set(DWIFI_SSID "whatamesh")
# set(DWIFI_PASSWORD "gA2of96yQsgk")
# set(CMAKE_BUILD_TYPE "Debug")


if (PICO_SDK_VERSION_STRING VERSION_LESS "1.3.0")
log(FATAL_ERROR "Raspberry Pi Pico SDK version 1.3.0 (or later) required. Your version is ${PICO_SDK_VERSION_STRING}")
endif()

set(CMAKE_BUILD_TYPE "Debug")
set(PICO_DEOPTIMIZED_DEBUG 1)
log("initializing pico SDK")
pico_sdk_init()

# log("importing STK")
# include(${CMAKE_CURRENT_LIST_DIR}/cmake/stk_import.cmake)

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
