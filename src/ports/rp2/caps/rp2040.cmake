beginsection("RP2040_CAPS")

include(${CMAKE_CURRENT_LIST_DIR}/rp2xxx.cmake)

# 0x20000000 - 0x20040000 = 256KB SRAM, striped across 4 64k banks
# 0x20040000 - 0x20042000 = 8KB SRAM, 2 non-striped 4k banks available for anything, e.g. proc stack, etc.
# # total 264KB SRAM

t3_add_board_specs(BOARD_CPU_COUNT 1)
t3_add_board_specs(BOARD_CPU1_MODEL "Cortex-M0+")
t3_add_board_specs(BOARD_CPU1_CORES 2)

t3_add_board_specs(BOARD_ROM_START 0x00000000U)
t3_add_board_specs(BOARD_ROM_END 0x10000000U)
t3_add_board_specs(BOARD_FLASH_START 0x10000000U)
t3_add_board_specs(BOARD_FLASH_END 0x20000000U)
t3_add_board_specs(BOARD_RAM_START 0x20000000U)
t3_add_board_specs(BOARD_RAM_END 0x20042000U)
t3_add_board_specs(BOARD_RAM_SIZE 270336)
t3_add_board_specs(BOARD_STACK_START 0x20040000)
t3_add_board_specs(BOARD_STACK_END 0x20042000)
t3_add_board_specs(BOARD_STACK_SIZE 8192)
t3_add_board_specs(BOARD_STACK0_START 0x20040000)
t3_add_board_specs(BOARD_STACK0_SIZE 4096)
t3_add_board_specs(BOARD_STACK1_START 0x20041000)
t3_add_board_specs(BOARD_STACK1_SIZE 4096)

t3_add_board_specs(BOARD_PIN_COUNT 29)
t3_add_board_specs(BOARD_ADC_COUNT 3)
t3_add_board_specs(BOARD_DAC_COUNT 0)
t3_add_board_specs(BOARD_UART_COUNT 2)
t3_add_board_specs(BOARD_SPI_COUNT 2)
t3_add_board_specs(BOARD_I2C_COUNT 2)
t3_add_board_specs(BOARD_CAN_COUNT 0)
t3_add_board_specs(BOARD_DMA_CTRL_COUNT 1)
t3_add_board_specs(BOARD_DMA_CH_COUNT 12)
t3_add_board_specs(BOARD_PWMOUT_COUNT 16)
t3_add_board_specs(BOARD_IRQ_COUNT 32)
t3_add_board_specs(BOARD_CPU_COUNT 1)
t3_add_board_specs(BOARD_CPU_CORE_COUNT 2)
t3_add_board_specs(BOARD_CLK_COUNT 2)
t3_add_board_specs(BOARD_PIO_COUNT 2)
t3_add_board_specs(BOARD_HSTX_COUNT 0)


t3_add_board_specs(__RP2040__ 1)
t3_add_board_specs(RP2_CHIPSET "RP2040")

t3_add_available_hw_caps(
    HW_DIVIDER
    HW_RTC
)


endsection()
