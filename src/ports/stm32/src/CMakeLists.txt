begin_section("T3_STM32")

t3_add_library(t3_stm32
    __init__.c
    gpio.c
    board.c
)

target_include_directories(t3_stm32 PUBLIC ${CMAKE_CURRENT_LIST_DIR}/inc)

t3_target_link_libraries(t3_stm32
    stm32_sdk
    t3_hal
    t3_io_pins
    t3_io_board
)

t3_configure_target(t3_stm32)

end_section()