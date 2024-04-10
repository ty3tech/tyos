begin_section("T3_STM32")

# add_library(t3_stm32 INTERFACE
#     sys.c
#     time.c
#     gpio.c
#     board.c
#     uart.c
# )
# t3_add_target(t3_stm32)

t3_add_library(${HAL_LIB_NAME}
    sys.c
    time.c
    gpio.c
    board.c
    uart.c
)

t3_add_include_paths(
    ${CMAKE_CURRENT_LIST_DIR}/inc
)
# target_include_directories(${HAL_LIB_NAME} PUBLIC ${CMAKE_CURRENT_LIST_DIR}/inc)

t3_target_link_libraries(${HAL_LIB_NAME}
    t3_hal
    t3_io_pins
    t3_io_board
    stm32_sdk
)

# t3_configure_target(${HAL_LIB_NAME} INTERFACE)

end_section()