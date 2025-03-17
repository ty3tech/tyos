beginsection("RP2350_CAPS")

include(${CMAKE_CURRENT_LIST_DIR}/rp2xxx.cmake)

t3_add_board_specs(BOARD_PIN_COUNT 29)
t3_add_board_specs(BOARD_ADC_COUNT 3)
t3_add_board_specs(BOARD_DAC_COUNT 0)
t3_add_board_specs(BOARD_UART_COUNT 2)
t3_add_board_specs(BOARD_SPI_COUNT 2)
t3_add_board_specs(BOARD_I2C_COUNT 2)
t3_add_board_specs(BOARD_CAN_COUNT 0)
t3_add_board_specs(BOARD_DMA_CTRL_COUNT 1)
t3_add_board_specs(BOARD_DMA_CH_COUNT 12)
t3_add_board_specs(BOARD_PWM_COUNT 24)
t3_add_board_specs(BOARD_IRQ_COUNT 52)
t3_add_board_specs(BOARD_CPU_COUNT 2)
t3_add_board_specs(BOARD_CLK_COUNT 2)
t3_add_board_specs(BOARD_PIO_COUNT 3)
t3_add_board_specs(BOARD_HSTX_COUNT 1)


t3_add_board_specs(RP2350 1)
t3_add_board_specs(RP2_CHIPSET "RP2350")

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
    HW_FLASH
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
