
set(AVR_MCU atmega324p)
set(BOARD atmega324p)
set(AVR_H_FUSE 0xd9)
set(AVR_L_FUSE 0xc3)

t3_add_board_specs(F_CPU 16000000)
t3_add_board_specs(BAUD 115200)
t3_add_board_specs(__AVR_ATmega324P__)

t3_add_board_specs(BOARD_PIN_COUNT 32)
t3_add_board_specs(BOARD_ADC_COUNT 8)
t3_add_board_specs(BOARD_DAC_COUNT 0)
t3_add_board_specs(BOARD_UART_COUNT 2)
t3_add_board_specs(BOARD_SPI_COUNT 1)
t3_add_board_specs(BOARD_I2C_COUNT 0)


t3_add_hal_caps(
    HAL_CAPS_IO_PINS
    HAL_CAPS_UART
)
