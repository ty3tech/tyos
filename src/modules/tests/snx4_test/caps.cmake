beginsection("MOD_SNx4_TEST_CAPS")

t3_add_hal_reqs(
    HAL_PIO
)

t3_add_os_reqs(
    CORE_RAND
    CORE_LOG

    IO_BOARD
    IO_GPIO

    IC_SNx4
    IC_SNx4595
    IC_SNx4165
)

endsection()