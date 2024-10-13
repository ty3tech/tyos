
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
    SRC_DIRS "."
    INCLUDE_DIRS "./inc"
    REQUIRES ${COMPONENTS}
)

# message("creating prebuilt lib gtrpal_os to link to include(CPackComponent) ${COMPONENT_LIB}")
# add_prebuilt_library(gtrpal_os "libgtrpal.a")
# target_link_libraries(${COMPONENT_LIB} PUBLIC gtrpal_os)

foreach (lib IN LISTS T3_LINK_LIBS)
    message("linking lib ${lib} file lib${lib}.a with COMPONENT ${COMPONENT_LIB}")
    # add_prebuilt_library(idf_${lib} "lib${lib}.a" REQUIRES idf::t3_esp32)
    # target_link_libraries(${COMPONENT_LIB} PUBLIC idf_${lib})
    target_link_libraries(${COMPONENT_LIB} PUBLIC ${lib})
endforeach()

# add_prebuilt_library(idf_t3_core "libt3_core.a")
# message("linking t3 libs ${T3_LINK_LIBS} to COMPONENT ${COMPONENT_LIB}")
# target_link_libraries(${COMPONENT_LIB} PUBLIC ${T3_LINK_LIBS})
