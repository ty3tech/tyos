

set(PICO_DEOPTIMIZED_DEBUG 1)
log("initializing pico SDK")
pico_sdk_init()


# Pull in SDK (must be before project)
log("including pico_sdk")
include(pico_sdk_import.cmake)

# TODO: make optional
log("including pico_extras")
include(pico_extras_import_optional.cmake)

include(pico_hal.cmake)

if (PICO_SDK_VERSION_STRING VERSION_LESS "1.3.0")
    log(FATAL_ERROR "Raspberry Pi Pico SDK version 1.3.0 (or later) required. Your version is ${PICO_SDK_VERSION_STRING}")
endif()