beginsection("RP2040_CAPS")

t3_add_board_specs(BOARD_ADC_VREF 3.3)
t3_add_board_specs(BOARD_GPIO_VREF 3.3)

t3_add_board_specs(
    HAL_TICKS_PER_SEC=1000000
)

t3_add_board_specs(
    __RP2__=1
)

t3_add_available_hw_caps(
    HW_ADC
    HW_ATOMIC
    # HW_DAC
    # HW_AES
    HW_CLOCK
    HW_DIVIDER
    # HW_DAC
    HW_DMA
    # HW_DMA_EX
    HW_GPIO
    HW_I2C
    # HW_I2C_EX
    # HW_I2S
    HW_IRQ
    HW_MATH
    HW_PIO
    HW_PWM_OUT
    # HW_PWM_IN
    # HW_PWR
    # HW_PWR_EX
    HW_RAND
    # HW_RTC
    HW_SPI
    HW_TIME
    HW_UART
    # HW_WIFI
    # HW_BLE
)


endsection()
