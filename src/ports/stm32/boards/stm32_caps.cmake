
# common for all stm32 boards

t3_add_board_specs(
    HAL_TICKS_PER_SECOND=1000
)

t3_add_hal_caps(
    HAL_CAPS_PWR
    HAL_CAPS_TIME
    HAL_CAPS_TIME_EX
)

t3_add_mods(
    T3_MOD_CORE_TIME
    T3_MOD_CORE_LOG
)