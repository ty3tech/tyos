# if (NOT TARGET __reqs_marker)
#     add_library(__reqs_marker INTERFACE)

    include($ENV{GTRPAL_DIR}/tools/cmake/t3.cmake)
    include(${T3_CMAKE_PATH}/utils.cmake)
    include(${T3_CMAKE_PATH}/caps.cmake)

    set(CMAKE_BINARY_DIR $ENV{GTRPAL_DIR}/build)

    list(APPEND COMPONENTS
        hal
        newlib
        esptool_py
        esp_hw_support
        esp_driver_gpio
        spi_flash
        esp_driver_gptimer
        esp_timer
        main
    )

    macro(add_req_dependency req_type req)
        invoke(t3_has_${req_type}_caps req)
        if (${OUT_ENABLED})
            list(APPEND COMPONENTS ${ARGN})
        endif()
    endmacro()


    add_req_dependency(hal WIFI esp_netif driver esp_wifi vfs)


    list(REMOVE_DUPLICATES COMPONENTS)

    list(APPEND T3_LINK_LIBS
        t3_common
        t3_hal
        t3_core
        t3_io
        t3_sys
    )
    list(REMOVE_DUPLICATES T3_LINK_LIBS)
# endif()