beginsection("RP2xxx_CAPS")

t3_add_board_specs(BOARD_ADC_VREF 3.3)
t3_add_board_specs(BOARD_GPIO_VREF 3.3)

t3_add_board_specs(BOARD_CPU_BRAND "ARM")

t3_add_board_specs(
    HAL_TICKS_PER_SEC=1000000
)

t3_add_board_specs(
    __RP2__=1
)

t3_add_available_hw_caps(
    HW_ADC
    HW_ATOMIC
    HW_CLOCK
    HW_CPU
    HW_DIVIDER
    HW_DMA
    HW_GPIO
    HW_I2C
    HW_IRQ
    HW_MATH
    HW_PIO
    HW_PWM_OUT
    HW_RAND
    HW_SPI
    HW_TIME
    HW_UART
    HW_MULTICORE
    HW_FLASH
    HW_USB
)


endsection()
