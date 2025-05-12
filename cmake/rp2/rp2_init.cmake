beginsection("RP2_INIT")

if (NOT DEFINED PICO_SDK_PATH)
    var(PICO_SDK_PATH ${T3_PORTS_PATH}/rp2/sdk)
else()
    info("PICO_SDK_PATH already set to ${PICO_SDK_PATH}")
endif()

if (NOT DEFINED PICO_BOARD)
    string(REPLACE "rp2" "" rp2_board "${HAL_BOARD}")
    var(PICO_BOARD "${rp2_board}")
endif()

# include(${CMAKE_CURRENT_LIST_DIR}/rp2_toolchain.cmake)

# # Pull in SDK (must be before project)
# info("including pico_sdk")
# include(${CMAKE_CURRENT_LIST_DIR}/pico_sdk_import.cmake)


# TODO: make optional
# info("including pico_extras")
# include(${CMAKE_CURRENT_LIST_DIR}/pico_extras_import_optional.cmake)

# include(pico_hal.cmake)

info("including pico_sdk_init")
include(${PICO_SDK_PATH}/pico_sdk_init.cmake)

set(PICO_DEOPTIMIZED_DEBUG 1)



if (PICO_SDK_VERSION_STRING VERSION_LESS "1.3.0")
    info(FATAL_ERROR "Raspberry Pi Pico SDK version 1.3.0 (or later) required. Your version is ${PICO_SDK_VERSION_STRING}")
endif()

endsection()