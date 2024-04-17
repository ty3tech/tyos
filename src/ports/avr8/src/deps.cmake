t3_target_link_libraries(t3_avr
    t3_avr_core
    t3_avr_uart
    t3_avr_board
    t3_avr_io
)

t3_target_link_libraries(t3_avr_core
)

t3_target_link_libraries(t3_avr_uart
    t3_avr_core
)

t3_target_link_libraries(t3_avr_board
    t3_avr_core
    t3_io_board
    t3_core_log
)

t3_target_link_libraries(t3_avr_io
    t3_avr_core
    t3_io_pins
    t3_core_log
)

