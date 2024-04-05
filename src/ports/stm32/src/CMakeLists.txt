begin_section("T3_STM32")

add_library(t3_stm32
    __init__.c
    gpio.c
)

target_include_directories(t3_stm32 PUBLIC ${CMAKE_CURRENT_LIST_DIR}/inc)

t3_target_link_libraries(t3_stm32
    stm32_sdk
    t3_core
    t3_hal
)

t3_configure_target(t3_stm32)

end_section()