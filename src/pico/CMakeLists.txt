# t3_add_library(t3_pico
#     ${CMAKE_CURRENT_LIST_DIR}/time.c
#     ${CMAKE_CURRENT_LIST_DIR}/rand.c
#     ${CMAKE_CURRENT_LIST_DIR}/math.c
#     ${CMAKE_CURRENT_LIST_DIR}/io.c
#     ${CMAKE_CURRENT_LIST_DIR}/board.c
#     ${CMAKE_CURRENT_LIST_DIR}/bus.c
#     ${CMAKE_CURRENT_LIST_DIR}/pwm.c
# )

# t3_configure_target(t3_pico)

# t3_target_link_libraries(t3_pico INTERFACE 
#     pico_stdlib
#     pico_runtime
#     pico_rand
#     hardware_pwm
#     hardware_spi
#     hardware_adc
#     hardware_pio
#     t3_hal
#     t3_core 
# )


# pack(src_list
#     ${CMAKE_CURRENT_LIST_DIR}/time.c
#     ${CMAKE_CURRENT_LIST_DIR}/rand.c
#     ${CMAKE_CURRENT_LIST_DIR}/math.c
#     ${CMAKE_CURRENT_LIST_DIR}/io.c
#     ${CMAKE_CURRENT_LIST_DIR}/board.c
#     ${CMAKE_CURRENT_LIST_DIR}/bus.c
#     ${CMAKE_CURRENT_LIST_DIR}/pwm.c
# )

# t3_add_impl_library(t3_pico ${src_list})

