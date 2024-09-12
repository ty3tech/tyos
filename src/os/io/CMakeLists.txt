beginsection("T3_IO")

t3_create_std_lib()
t3_target_source_dir(t3_io ${CMAKE_CURRENT_LIST_DIR}/displays INTERFACE)

t3_mirrored_link_libraries(t3_io INTERFACE
    t3_hal
    t3_core
)

# if ("${HAL_TARGET}" STREQUAL "rp2")
#     log("generating PIO header for sn74595")
#     pico_generate_pio_header(t3_io ${CMAKE_CURRENT_LIST_DIR}/sn74595.pio)
# endif()

endsection()