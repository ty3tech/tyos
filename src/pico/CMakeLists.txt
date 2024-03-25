pack(h_list)
t3_add_headers_library(t3_pico)

pack(src_list
    ${CMAKE_CURRENT_LIST_DIR}/time.c
    ${CMAKE_CURRENT_LIST_DIR}/rand.c
    ${CMAKE_CURRENT_LIST_DIR}/math.c
    ${CMAKE_CURRENT_LIST_DIR}/io.c
    ${CMAKE_CURRENT_LIST_DIR}/board.c
    ${CMAKE_CURRENT_LIST_DIR}/bus.c
    ${CMAKE_CURRENT_LIST_DIR}/pwm.c
)

t3_add_impl_library(t3_pico ${src_list})

t3_mirrored_target_link_libraries(t3_pico INTERFACE 
    pico_stdlib
    pico_runtime
    pico_multicore
    pico_sync_sem
    hardware_pwm
    hardware_spi
    hardware_adc
    hardware_pio
    t3_core 
    t3_hal
)
