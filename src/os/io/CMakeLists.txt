beginsection("T3_IO")

t3_create_std_lib()
t3_target_source_dir(t3_io ${CMAKE_CURRENT_LIST_DIR}/displays INTERFACE)

t3_mirrored_link_libraries(t3_io INTERFACE
    t3_hal
    t3_core
)

# t3_add_os_module(pins)
# t3_add_os_module(pwm)
# t3_add_os_module(bus)
# t3_add_os_module(uart)
# t3_add_os_module(board)
# t3_add_os_module(mcp3200)
# t3_add_os_module(lcd)
# t3_add_os_module(peak_detect)
# t3_add_os_module(sn74595)
# t3_add_os_module(controls)
# t3_add_os_library(io)

# include(deps.cmake)


if ("${HAL_TARGET}" STREQUAL "rp2")
    log("generating PIO header for sn74595")
    pico_generate_pio_header(t3_io ${CMAKE_CURRENT_LIST_DIR}/sn74595.pio)
endif()

endsection()