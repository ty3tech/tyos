pack(h_list)
t3_add_headers_library(t3_io)

pico_generate_pio_header(t3_io_headers ${CMAKE_CURRENT_LIST_DIR}/sn74595.pio)

pack(src_list
    ${CMAKE_CURRENT_LIST_DIR}/io.c
    ${CMAKE_CURRENT_LIST_DIR}/pwm.c
    ${CMAKE_CURRENT_LIST_DIR}/bus.c
    ${CMAKE_CURRENT_LIST_DIR}/sn74595.c
    ${CMAKE_CURRENT_LIST_DIR}/mcp3200.c
    ${CMAKE_CURRENT_LIST_DIR}/peak_detect.c
    ${CMAKE_CURRENT_LIST_DIR}/controls.c
    ${CMAKE_CURRENT_LIST_DIR}/lcd.c
)

pack(lib_list
    hardware_pwm
    hardware_spi
    hardware_adc
)

t3_add_impl_library(t3_io ${src_list} ${lib_list})

t3_mirrored_target_link_libraries(t3_io INTERFACE t3_core t3_hal hardware_pwm hardware_spi hardware_pio hardware_adc)