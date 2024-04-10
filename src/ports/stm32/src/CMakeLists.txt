begin_section("T3_STM32")

# add_library(t3_stm32 INTERFACE
#     sys.c
#     time.c
#     gpio.c
#     board.c
#     uart.c
# )
# t3_add_target(t3_stm32)

t3_add_library(t3_stm32
    sys.c
    time.c
    gpio.c
    board.c
    uart.c
)

target_include_directories(t3_stm32 PUBLIC ${CMAKE_CURRENT_LIST_DIR}/inc)

t3_target_link_libraries(t3_stm32
    stm32_sdk
    t3_hal
    t3_io_pins
    t3_io_board
)

t3_configure_target(t3_stm32 INTERFACE)

end_section()