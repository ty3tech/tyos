pack(h_list)
t3_add_headers_library(t3_pico)

pack(src_list
    ${CMAKE_CURRENT_LIST_DIR}/board.c
)

pack(lib_list
    hardware_pwm
    hardware_spi
    hardware_adc
)

t3_add_impl_library(t3_pico ${src_list} ${lib_list})

# t3_mirrored_target_link_libraries(t3_io INTERFACE t3_core)
