t3_add_executable(gtrpal_menu
    # gtrpal_menu.h
    main_stm.c
    # uart_test.c
)

t3_target_link_libraries(gtrpal_menu
    t3_hal
    t3_core_time
    t3_core_log
    t3_io_pins
    t3_io_board
    t3_io_uart
    stm32_sdk
    t3_stm32
)

