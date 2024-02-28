cmake_minimum_required(VERSION 3.12)


cmake_policy(SET CMP0140 NEW)


# Pull in SDK (must be before project)
# include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)
message("including pico_sdk")
include(pico_sdk_import.cmake)

message("including pico_extras")
include(pico_extras_import_optional.cmake)

project(t3 C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

include(cmake/utils.cmake)

set(ENV{T3_SRC_DIR} "${CMAKE_CURRENT_LIST_DIR}/src")
# set(CACHE EMPTY "")
# dump_env_variables()
# dump_scope_variables()

# set(CMAKE_CXX_VISIBLITY_PRESET hidden)
# set(CMAKE_VISIBILITY_INLINE_HIDDEN YES)

# include(GenerateExportHeader)
# include(CMakePackageConfigHelpers)

# configure_package_config_file (
#   ${CMAKE_CURRENT_SOURCE_DIR}/t3Config.cmake.in
#   ${CMAKE_CURRENT_BINARY_DIR}/t3Config.cmake
#   INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/t3
# )

# write_basic_package_version_file(
#     ${CMAKE_CURRENT_BINARY_DIR}/t3ConfigVersion.cmake
#     VERSION ${PROJECT_VERSION}
#     COMPATIBILITY SameMajorVersion
# )

# install("${CMAKE_INSTALL_LIBDIR}/cmake/t3/t3ConfigVersion.cmake")

set(DPICO_BOARD "pico_w")
set(DWIFI_SSID "whatamesh")
set(DWIFI_PASSWORD "gA2of96yQsgk")
set(CMAKE_BUILD_TYPE "Debug")


if (PICO_SDK_VERSION_STRING VERSION_LESS "1.3.0")
    message(FATAL_ERROR "Raspberry Pi Pico SDK version 1.3.0 (or later) required. Your version is ${PICO_SDK_VERSION_STRING}")
endif()

message("Initializing the SDK")
pico_sdk_init()

# include(example_auto_set_url.cmake)

message("adding src dir")
add_subdirectory(src)

add_compile_options(-Wall
        -Wno-format          # int != int32_t as far as the compiler is concerned because gcc has int32_t as long int
        -Wno-unused-function # we have some for the docs that aren't called
        )
if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
    add_compile_options(-Wno-maybe-uninitialized)
endif()
