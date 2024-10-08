beginsection("T3_ESP32")

log("creating ESP32 target ${HAL_LIB_NAME}")

global_read(components IDF_COMPONENTS)

# idf_component_register(
#     SRC_DIRS ${CMAKE_CURRENT_LIST_DIR}
#     INCLUDE_DIRS ${CMAKE_CURRENT_LIST_DIR}/inc
#     REQUIRES ${components}
# )
set(OUT_IMPL_LIB __t3_esp32)

t3_create_lib(LIB_NAME ${HAL_TARGET})

if (NOT "${OUT_IMPL_LIB}" STREQUAL "${HAL_LIB_NAME}")
    error("OUT_IMPL_LIB: ${OUT_IMPL_LIB} is not the same as HAL_LIB_NAME: ${HAL_LIB_NAME}")
endif()

list(TRANSFORM components PREPEND "idf::")

t3_mirrored_link_libraries(${OUT_IMPL_LIB}
    LIBS
    t3_common
    t3_hal
    t3_core 
    t3_sys
    ${components}
)

# t3_mirrored_link_libraries(${OUT_IMPL_LIB}
#     SCOPE PUBLIC
#     LIBS ${components}
# )


# foreach(component ${components})
#     log("linking ${OUT_IMPL_LIB} to idf::${component}")
#     target_link_libraries(${OUT_IMPL_LIB} idf::${component})
# endforeach()
    


endsection()