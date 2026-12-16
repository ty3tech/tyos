#include "t3/io/board.h"
#include "t3/rp2/board.h"
#include "t3/rp2/cpu.h"
#include "t3/core/log.h"
#include "hardware/platform_defs.h"
#include "hardware/regs/addressmap.h"
#if defined(__riscv) && PICO_FORBID_ARM_HEADERS_ON_RISCV

#else
#include "hardware/structs/nvic.h"
#endif

    // HW_DEVICE_TYPE_UNKNOWN,
    // HW_DEVICE_TYPE_RAM,
    // HW_DEVICE_TYPE_GPIO,
    // HW_DEVICE_TYPE_PWM,
    // HW_DEVICE_TYPE_ADC,
    // HW_DEVICE_TYPE_DAC,
    // HW_DEVICE_TYPE_SPI,
    // HW_DEVICE_TYPE_I2C,
    // HW_DEVICE_TYPE_UART,
    // HW_DEVICE_TYPE_DMA,
    // HW_DEVICE_TYPE_IRQ,
    // HW_DEVICE_TYPE_STORAGE,
    // HW_DEVICE_TYPE_CUSTOM,
    // HW_DEVICE_TYPE_COUNT,

#if OS_CAPS(IO_BOARD)

code_t hal_board_get_hw_device_addr(board_t *self, hw_device_type_t type, inst_num_t inst_num, hw_device_t *device) {
    
    switch (type) {
        case HW_DEVICE_TYPE_RAM:
            device->base_addr = (ptr_t)SRAM_BASE;
            return CODE_SUCCESS;
        case HW_DEVICE_TYPE_GPIO:
            device->base_addr = (ptr_t)IO_BANK0_BASE;
            return CODE_SUCCESS;
        case HW_DEVICE_TYPE_PWM:
            device->base_addr = (ptr_t)PWM_BASE;
            return CODE_SUCCESS;
        case HW_DEVICE_TYPE_ADC:
            device->base_addr = (ptr_t)ADC_BASE;
            return CODE_SUCCESS;
        case HW_DEVICE_TYPE_SPI:
            if (inst_num == 0) {
                device->base_addr = (ptr_t)SPI0_BASE;
                return CODE_SUCCESS;
            } else if (inst_num == 1) {
                device->base_addr = (ptr_t)SPI1_BASE;
                return CODE_SUCCESS;
            }
            return CODE_INVALID_INST;
        case HW_DEVICE_TYPE_I2C:
            if (inst_num == 0) {
                device->base_addr = (ptr_t)I2C0_BASE;
                return CODE_SUCCESS;
            } else if (inst_num == 1) {
                device->base_addr = (ptr_t)I2C1_BASE;
                return CODE_SUCCESS;
            }
            return CODE_INVALID_INST;
        case HW_DEVICE_TYPE_UART:
            if (inst_num == 0) {
                device->base_addr = (ptr_t)UART0_BASE;
                return CODE_SUCCESS;
            } else if (inst_num == 1) {
                device->base_addr = (ptr_t)UART1_BASE;
                return CODE_SUCCESS;
            }
            return CODE_INVALID_INST;
        case HW_DEVICE_TYPE_DMA:
            device->base_addr = (ptr_t)DMA_BASE;
            return CODE_SUCCESS;
        case HW_DEVICE_TYPE_IRQ:
#if defined(__riscv) && PICO_FORBID_ARM_HEADERS_ON_RISCV
            return CODE_UNIMPLEMENTED;
#else
            device->base_addr = (ptr_t)nvic_hw;
            return CODE_SUCCESS;
#endif
        case HW_DEVICE_TYPE_STORAGE:
            if (inst_num == 0) {
                device->base_addr = (ptr_t)XIP_BASE;
                return CODE_SUCCESS;
            }
            return CODE_INVALID_INST;
        case HW_DEVICE_TYPE_PIO:
            if (inst_num == 0) {
                device->base_addr = (ptr_t)PIO0_BASE;
                return CODE_SUCCESS;
            } else if (inst_num == 1) {
                device->base_addr = (ptr_t)PIO1_BASE;
                return CODE_SUCCESS;
            } else if (inst_num == 2) {
                device->base_addr = (ptr_t)PIO2_BASE;
                return CODE_SUCCESS;
            }
            return CODE_INVALID_INST;
        default:
            device->base_addr = NULL;
            return CODE_UNSUPPORTED;
    }
}

#endif