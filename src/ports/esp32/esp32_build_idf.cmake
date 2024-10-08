beginsection("ESP32_BUILD_IDF")

set(targets "esp32" "esp32s2" "esp32s3" "esp32c3" "esp32c2" "esp32c6" "esp32h2" "esp32p4")

global_add(IDF_COMPONENTS
    newlib
    esptool_py
    esp_driver_gpio
    # t3_esp32
)

global_read(components IDF_COMPONENTS)

log("building idf for ${IDF_TARGET}")
log("including components: ${components}")


include($ENV{IDF_PATH}/tools/cmake/idf.cmake)


if("${IDF_TARGET}" IN_LIST targets)
    # Include for ESP-IDF build system functions
    # Create idf::{target} and idf::freertos static libraries
    log("building idf for ${IDF_TARGET}")

    idf_build_process("${IDF_TARGET}"
                    # try and trim the build; additional components
                    # will be included as needed based on dependency tree
                    #
                    # although esptool_py does not generate static library,
                    # processing the component is needed for flashing related
                    # targets and file generation
                    PROJECT_DIR ${CMAKE_CURRENT_LIST_DIR}/src
                    COMPONENTS ${components}
                    SDKCONFIG_DEFAULTS ${CMAKE_CURRENT_LIST_DIR}/sdkconfig.defaults
                    BUILD_DIR ${CMAKE_BINARY_DIR})
else()
    message(WARNING "Unknown target ${IDF_TARGET}, creating stubs for esp32 instead")
endif()


# Link the static libraries to the executable later


endsection()