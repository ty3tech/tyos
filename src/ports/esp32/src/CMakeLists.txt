beginsection("T3_ESP32")

log("creating ESP32 target ${HAL_LIB_NAME}")

t3_create_lib(LIB_NAME ${HAL_TARGET})

t3_mirrored_link_libraries(${HAL_LIB_NAME} INTERFACE
    t3_common
    t3_hal
    t3_core 
    t3_sys
)
global_read(components IDF_COMPONENTS)



foreach(component ${components})
    log("linking ${HAL_LIB_NAME} to idf::${component}")
    target_link_libraries(${HAL_LIB_NAME} INTERFACE idf::${component})
endforeach()
    


endsection()