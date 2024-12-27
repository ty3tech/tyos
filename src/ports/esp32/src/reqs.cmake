message("importing t3.cmake")
include($ENV{GTRPAL_DIR}/tools/cmake/t3.cmake)
include(${T3_CMAKE_PATH}/utils.cmake)
include(${T3_CMAKE_PATH}/caps.cmake)

message("importing config_defaults.generated.cmake")
include(${T3_CMAKE_PATH}/__generated/config_defaults.generated.cmake)

set(GTRPAL_OUT_DIR ${CMAKE_BINARY_DIR}/gtrpal)
message("GTRPAL_BUILD_DIR=${GTRPAL_BUILD_DIR}")

set(CMAKE_BINARY_DIR $ENV{GTRPAL_DIR}/build)
# set(CMAKE_BINARY_DIR ${CMAKE_BINARY_DIR}/t3_esp32)
# message("CMAKE_BINARY_DIR=${CMAKE_BINARY_DIR}")

file(READ ${GTRPAL_OUT_DIR}/gtrpal.src gtrpal_sources)
file(READ ${GTRPAL_OUT_DIR}/gtrpal.inc gtrpal_inc_dirs)
file(READ ${GTRPAL_OUT_DIR}/gtrpal.specs gtrpal_specs)
file(READ ${GTRPAL_OUT_DIR}/gtrpal.caps gtrpal_caps)
file(READ ${GTRPAL_OUT_DIR}/gtrpal.defs gtrpal_defs)

# global_add(CAPS ${gtrpal_caps})

macro(add_req_dependency req)
    # string(TOUPPER ${req_type} req_prefix)
    # t3_has_caps(${req})
    # invoke(t3_has_caps ${req_prefix}_req)

    if (${req} IN_LIST gtrpal_caps)
        message("dependency found, adding components: ${ARGN}")
        list(APPEND COMPONENTS ${ARGN})
    else()
        message("dependency not found")
    endif()
endmacro()


if (DEFINED COMPONENTS)
    set(COMPONENTS "")
endif()

list(APPEND COMPONENTS
    hal
    newlib
    esptool_py
    esp_hw_support
    esp_driver_gpio
    app_trace
    spi_flash
    nvs_flash
    esp_driver_gptimer
    esp_timer
    esp_event
)


add_req_dependency(HAL_WIFI esp_wifi)
add_req_dependency(OS_NET_TCP tcp_transport)
add_req_dependency(OS_NET_HTTP_CLIENT esp_http_client)
add_req_dependency(OS_NET_HTTP_SERVER esp_http_server)
add_req_dependency(HAL_SPI esp_driver_spi)

message("T3_ESP32 REQUIRED COMPONENTS: ${COMPONENTS}")

list(APPEND COMPONENTS
    main
)

list(REMOVE_DUPLICATES COMPONENTS)

list(APPEND T3_LINK_LIBS
    t3_common
    t3_hal
    t3_core
    t3_io
    t3_sys
)
list(REMOVE_DUPLICATES T3_LINK_LIBS)