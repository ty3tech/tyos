beginsection("ESP32_BUILD_IDF")


info("building idf for ${IDF_TARGET}")
info("including components: $ENV{T3_ESP32_COMPONENTS}")


include($ENV{IDF_PATH}/tools/cmake/idf.cmake)


# Include for ESP-IDF build system functions
# Create idf::{target} and idf::freertos static libraries
info("building idf for ${IDF_TARGET}")

idf_build_process("${IDF_TARGET}"
                # try and trim the build; additional components
                # will be included as needed based on dependency tree
                #
                # although esptool_py does not generate static library,
                # processing the component is needed for flashing related
                # targets and file generation
                PROJECT_DIR ${CMAKE_CURRENT_LIST_DIR}/src
                COMPONENTS $ENV{T3_ESP32_COMPONENTS}
                SDKCONFIG_DEFAULTS ${CMAKE_CURRENT_LIST_DIR}/sdkconfig.defaults
                BUILD_DIR ${CMAKE_BINARY_DIR})


# Link the static libraries to the executable later


endsection()