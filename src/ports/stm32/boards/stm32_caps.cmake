
# common for all stm32 boards

t3_add_board_specs(
    HAL_TICKS_PER_SEC=1000
)

t3_add_hal_caps(
    HAL_CAPS_PWR
    HAL_CAPS_TIME
    HAL_CAPS_TIME_EX
)

t3_add_mods(
    OS_CAPS_CORE_TIME
    OS_CAPS_CORE_LOG
)