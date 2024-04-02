# t3_add_library(t3_io
#     ${CMAKE_CURRENT_LIST_DIR}/board.c
#     ${CMAKE_CURRENT_LIST_DIR}/io.c
#     ${CMAKE_CURRENT_LIST_DIR}/pwm.c
#     ${CMAKE_CURRENT_LIST_DIR}/bus.c
#     ${CMAKE_CURRENT_LIST_DIR}/sn74595.c
#     ${CMAKE_CURRENT_LIST_DIR}/mcp3200.c
#     ${CMAKE_CURRENT_LIST_DIR}/peak_detect.c
#     ${CMAKE_CURRENT_LIST_DIR}/controls.c
#     ${CMAKE_CURRENT_LIST_DIR}/lcd.c
#     ${CMAKE_CURRENT_LIST_DIR}/uart.c
# )

# t3_configure_target(t3_io)

if (HAL_TARGET EQUAL "pico")
pico_generate_pio_header(t3_io ${CMAKE_CURRENT_LIST_DIR}/sn74595.pio)
endif()


# t3_target_link_libraries(t3_io
#     # t3_config
#     t3_hal
#     t3_core_log
# )

# t3_target_link_libraries(t3_io_board PUBLIC
#     t3_io_io
# )

# t3_target_link_libraries(t3_io_controls PUBLIC
#     t3_core_events
# )

# pack(src_list
#     ${CMAKE_CURRENT_LIST_DIR}/io.c
#     ${CMAKE_CURRENT_LIST_DIR}/pwm.c
#     ${CMAKE_CURRENT_LIST_DIR}/bus.c
#     ${CMAKE_CURRENT_LIST_DIR}/sn74595.c
#     ${CMAKE_CURRENT_LIST_DIR}/mcp3200.c
#     ${CMAKE_CURRENT_LIST_DIR}/peak_detect.c
#     ${CMAKE_CURRENT_LIST_DIR}/controls.c
#     ${CMAKE_CURRENT_LIST_DIR}/lcd.c
# )


# t3_add_impl_library(t3_io ${src_list})

# t3_mirrored_target_link_libraries(t3_io INTERFACE t3_core t3_hal)