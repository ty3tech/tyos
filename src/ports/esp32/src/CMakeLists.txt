cmake_minimum_required(VERSION 3.16)


include(${CMAKE_CURRENT_LIST_DIR}/reqs.cmake)
# list(APPEND COMPONENTS
#     newlib
#     esptool_py
#     esp_driver_gpio
#     esp_flash
#     gtrpal_os
#     t3_esp32
#     main
# )

# set(ENV{T3_ESP32_COMPONENTS} ${COMPONENTS})

list(APPEND COMPONENT_DIRS $ENV{IDF_PATH}/components ${CMAKE_CURRENT_LIST_DIR}/components)
# list(APPEND COMPONENTS     
#     newlib
#     esptool_py
#     esp_driver_gpio
#     t3_esp32
#     main
# )
# list(APPEND COMPONENTS $ENV{T3_ESP32_COMPONENTS})
# set(ENV{SDKCONFIG_DEFAULTS} ${CMAKE_CURRENT_LIST_DIR}/sdkconfig.defaults)



include($ENV{IDF_PATH}/tools/cmake/project.cmake)

message("creating ESP32 project with components: ${COMPONENTS}")

# cmake_language(DEFER CALL project "${PORT_EXE_POST_BUILD}")
project(gtrpal)


# global_add(T3_LIBS __idf_t3_esp32 __idf_main)