t3_target_link_libraries(t3_io
    t3_io_mcp3200
    t3_io_bus
    t3_io_lcd
    t3_io_pins
    t3_io_pwm
    t3_io_peak_detect
    t3_io_uart
    t3_io_sn74595
    t3_io_controls
    t3_io_board
)

t3_target_link_libraries(t3_io_mcp3200
    t3_core_core
    t3_io_pins
    t3_io_bus
)

t3_target_link_libraries(t3_io_bus
    t3_core_core
    t3_io_pins
)

t3_target_link_libraries(t3_io_lcd
    t3_core_core
    t3_io_pins
    t3_core_log
)

t3_target_link_libraries(t3_io_pins
    t3_core_core
    t3_core_log
)

t3_target_link_libraries(t3_io_pwm
    t3_core_core
    t3_io_pins
)

t3_target_link_libraries(t3_io_peak_detect
    t3_core_core
    t3_io_pins
    t3_core_math
    t3_core_time
)

t3_target_link_libraries(t3_io_uart
    t3_core_core
)

t3_target_link_libraries(t3_io_sn74595
    t3_core_core
    t3_io_pins
    t3_io_bus
    t3_core_log
)

t3_target_link_libraries(t3_io_controls
    t3_core_core
    t3_core_time
    t3_core_events
    t3_core_math
    t3_io_pins
    t3_core_log
)

t3_target_link_libraries(t3_io_board
    t3_core_core
    t3_io_pins
    # t3_io_uart
    t3_core_log
)

