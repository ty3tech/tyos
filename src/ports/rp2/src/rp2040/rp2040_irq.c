#include "t3_common.h"
#include "t3/math.h"
#include "t3/rp2/core.h"
#include "t3/rp2/irq.h"
#include "t3/rp2/io.h"
#include "t3/rp2/dma.h"


#if __RP2040__
#if OS_CAPS(IO_IRQ)

#include "hardware/structs/nvic.h"
#include "hardware/regs/intctrl.h"
#include "hardware/regs/m0plus.h"



irq_type_t rp2_irq_num_to_type(inst_num_t inst_num) {
    if (inst_num <= TIMER_IRQ_3) {
        return IRQ_TYPE_TIMER;
    } else if (inst_num == PWM_IRQ_WRAP) {
        return IRQ_TYPE_PWM;
    } else if (inst_num == USBCTRL_IRQ) {
        return IRQ_TYPE_USB;
    } else if (inst_num == XIP_IRQ) {
        return IRQ_TYPE_XIP;
    } else if (inst_num <= PIO1_IRQ_1) {
        return IRQ_TYPE_PIO;
    } else if (inst_num <= DMA_IRQ_1) {
        return IRQ_TYPE_DMA;
    } else if (inst_num == IO_IRQ_BANK0) {
        return IRQ_TYPE_GPIO; // TODO: ??
    } else if (inst_num == IO_IRQ_QSPI) {
        return IRQ_TYPE_QSPI; // TODO: how to handle r/w hardware
    } else if (inst_num <= SIO_IRQ_PROC1) {
        return IRQ_TYPE_GPIO; // TODO: ??
    } else if (inst_num == CLOCKS_IRQ) {
        return IRQ_TYPE_CLOCK;
    } else if (inst_num <= SPI1_IRQ) {
        return IRQ_TYPE_SPI;
    } else if (inst_num <= UART1_IRQ) {
        return IRQ_TYPE_UART;
    } else if (inst_num == ADC_IRQ_FIFO) {
        return IRQ_TYPE_ADC;
    } else if (inst_num <= I2C1_IRQ) {
        return IRQ_TYPE_I2C;
    } else if (inst_num == RTC_IRQ) {
        return IRQ_TYPE_RTC;
    } else if (inst_num >= RP2_USER_IRQ_MIN && inst_num <= RP2_USER_IRQ_MAX) {
        return IRQ_TYPE_USER;
    } else {
        return IRQ_TYPE_UNKNOWN;
    }
}

inst_num_t rp2_irq_type_to_num(irq_type_t irq_type, inst_num_t sub_inst_num) {
    if (irq_type == IRQ_TYPE_ADC) {
        return (inst_num_t)ADC_IRQ_FIFO;
    } else if (irq_type == IRQ_TYPE_CLOCK) {
        return (inst_num_t)CLOCKS_IRQ;
    } else if (irq_type == IRQ_TYPE_DMA) {
        return (inst_num_t)clampu32(DMA_IRQ_0 + sub_inst_num, DMA_IRQ_0, DMA_IRQ_1);
    } else if (irq_type == IRQ_TYPE_GPIO) {
        return (inst_num_t)clampu32(SIO_IRQ_PROC0 + sub_inst_num, SIO_IRQ_PROC0, SIO_IRQ_PROC1);
        // return (inst_num_t)IO_IRQ_BANK0;
    } else if (irq_type == IRQ_TYPE_I2C) {
        return (inst_num_t)clampu32(I2C0_IRQ + sub_inst_num, I2C0_IRQ, I2C1_IRQ);
    } else if (irq_type == IRQ_TYPE_PIO) {
        return (inst_num_t)clampu32(PIO0_IRQ_0 + sub_inst_num, PIO0_IRQ_0, PIO1_IRQ_1);
    } else if (irq_type == IRQ_TYPE_PWM) {
        return (inst_num_t)PWM_IRQ_WRAP;
    } else if (irq_type == IRQ_TYPE_QSPI) {
        return (inst_num_t)IO_IRQ_QSPI;
    } else if (irq_type == IRQ_TYPE_RTC) {
        return (inst_num_t)RTC_IRQ;
    } else if (irq_type == IRQ_TYPE_SPI) {
        return (inst_num_t)clampu32(SPI0_IRQ + sub_inst_num, SPI0_IRQ, SPI1_IRQ);
    } else if (irq_type == IRQ_TYPE_TIMER) {
        return (inst_num_t)clampu32(TIMER_IRQ_0 + sub_inst_num, TIMER_IRQ_3, DMA_IRQ_1);
    } else if (irq_type == IRQ_TYPE_UART) {
        return (inst_num_t)clampu32(UART0_IRQ + sub_inst_num, UART0_IRQ, UART1_IRQ);
    } else if (irq_type == IRQ_TYPE_USB) {
        return (inst_num_t)USBCTRL_IRQ;
    } else if (irq_type == IRQ_TYPE_XIP) {
        return (inst_num_t)XIP_IRQ;
    } else {
        return (inst_num_t)INST_NUM_INVALID;
    }
}

irq_mask_tr hal_irq_get_pending_mask() {
    return *((io_rw_32 *) (PPB_BASE + M0PLUS_NVIC_ISPR_OFFSET));
}

irq_mask_tr hal_irq_get_enabled_mask() {
    return nvic_hw->icer;
}



static bool __irq_state_saved = false;
static volatile uint32_t __irq_iser_state = 0;

code_t hal_irq_disable_all() {
    if (__irq_state_saved) {
        return error(CODE_INVALID_STATE, "hal_irq_disable_all: irq state has already been saved, must call hal_irq_enable_all before calling hal_irq_disable_all again");
    }
    __irq_iser_state = nvic_hw->iser; // save current state
    __irq_state_saved = true;
    nvic_hw->iser = 0; // disable all interrupts
    return CODE_SUCCESS;
}

code_t hal_irq_enable_all() {
    if (!__irq_state_saved) {
        return error(CODE_INVALID_STATE, "hal_irq_enable_all: irq state was not previously saved by calling hal_irq_disable_all");
    }
    nvic_hw->iser = __irq_iser_state; // restore previous state
    __irq_iser_state = 0;
    __irq_state_saved = false;
    return CODE_SUCCESS;
}


#endif
#endif