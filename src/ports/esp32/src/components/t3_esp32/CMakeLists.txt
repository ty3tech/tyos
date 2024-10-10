
message("creating ESP32 target ${HAL_LIB_NAME}")



# list(APPEND ENV{T3_ESP32_COMPONENTS} gtrpal_os)

# if (DEFINED ENV{T3_ESP32_SOURCES})
#     list(APPEND sources $ENV{T3_ESP32_SOURCES})
# else()
#     set(sources "")
# endif()

# list(APPEND COMPONENTS $ENV{T3_ESP32_COMPONENTS})
# #     newlib
# #     esptool_py
# #     esp_driver_gpio
# # )
message("creating t3_esp32 component from ${CMAKE_CURRENT_LIST_DIR}")

include(${CMAKE_CURRENT_LIST_DIR}/../../reqs.cmake)

message("creating t3_esp32 component with reqs: ${COMPONENTS}")

idf_component_register(
    # SOURCES ${sources}
    SRC_DIRS ${CMAKE_CURRENT_LIST_DIR}
    INCLUDE_DIRS ${CMAKE_CURRENT_LIST_DIR}/inc
    REQUIRES ${COMPONENTS}
)

# add_prebuilt_library(gtrpal_os "libgtrpal.a")
# add_prebuilt_library(idf_t3_core "libt3_core.a")
message("linking t3 libs ${T3_LINK_LIBS} to COMPONENT ${COMPONENT_LIB}")
target_link_libraries(${COMPONENT_LIB} PUBLIC ${T3_LINK_LIBS})
# target_link_libraries(${COMPONENT_LIB} PUBLIC gtrpal_os)
