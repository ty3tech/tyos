#include "t3_common.h"
#include "t3/math.h"
#include "t3/rp2/core.h"
#include "t3/rp2/irq.h"
#include "t3/rp2/io.h"
#include "t3/rp2/dma.h"


#if __RP2350__
#if OS_CAPS(IO_IRQ)

#include "hardware/structs/nvic.h"
#include "hardware/regs/intctrl.h"


// typedef enum irq_num_rp2350 {
//     TIMER0_IRQ_0 = 0, ///< Select TIMER0's IRQ 0 output
//     TIMER0_IRQ_1 = 1, ///< Select TIMER0's IRQ 1 output
//     TIMER0_IRQ_2 = 2, ///< Select TIMER0's IRQ 2 output
//     TIMER0_IRQ_3 = 3, ///< Select TIMER0's IRQ 3 output
//     TIMER1_IRQ_0 = 4, ///< Select TIMER1's IRQ 0 output
//     TIMER1_IRQ_1 = 5, ///< Select TIMER1's IRQ 1 output
//     TIMER1_IRQ_2 = 6, ///< Select TIMER1's IRQ 2 output
//     TIMER1_IRQ_3 = 7, ///< Select TIMER1's IRQ 3 output
//     PWM_IRQ_WRAP_0 = 8, ///< Select PWM's IRQ_WRAP 0 output
//     PWM_IRQ_WRAP_1 = 9, ///< Select PWM's IRQ_WRAP 1 output
//     DMA_IRQ_0 = 10, ///< Select DMA's IRQ 0 output
//     DMA_IRQ_1 = 11, ///< Select DMA's IRQ 1 output
//     DMA_IRQ_2 = 12, ///< Select DMA's IRQ 2 output
//     DMA_IRQ_3 = 13, ///< Select DMA's IRQ 3 output
//     USBCTRL_IRQ = 14, ///< Select USBCTRL's IRQ output
//     PIO0_IRQ_0 = 15, ///< Select PIO0's IRQ 0 output
//     PIO0_IRQ_1 = 16, ///< Select PIO0's IRQ 1 output
//     PIO1_IRQ_0 = 17, ///< Select PIO1's IRQ 0 output
//     PIO1_IRQ_1 = 18, ///< Select PIO1's IRQ 1 output
//     PIO2_IRQ_0 = 19, ///< Select PIO2's IRQ 0 output
//     PIO2_IRQ_1 = 20, ///< Select PIO2's IRQ 1 output
//     IO_IRQ_BANK0 = 21, ///< Select IO_BANK0's IRQ output
//     IO_IRQ_BANK0_NS = 22, ///< Select IO_BANK0_NS's IRQ output
//     IO_IRQ_QSPI = 23, ///< Select IO_QSPI's IRQ output
//     IO_IRQ_QSPI_NS = 24, ///< Select IO_QSPI_NS's IRQ output
//     SIO_IRQ_FIFO = 25, ///< Select SIO's IRQ_FIFO output
//     SIO_IRQ_BELL = 26, ///< Select SIO's IRQ_BELL output
//     SIO_IRQ_FIFO_NS = 27, ///< Select SIO_NS's IRQ_FIFO output
//     SIO_IRQ_BELL_NS = 28, ///< Select SIO_NS's IRQ_BELL output
//     SIO_IRQ_MTIMECMP = 29, ///< Select SIO_IRQ_MTIMECMP's IRQ output
//     CLOCKS_IRQ = 30, ///< Select CLOCKS's IRQ output
//     SPI0_IRQ = 31, ///< Select SPI0's IRQ output
//     SPI1_IRQ = 32, ///< Select SPI1's IRQ output
//     UART0_IRQ = 33, ///< Select UART0's IRQ output
//     UART1_IRQ = 34, ///< Select UART1's IRQ output
//     ADC_IRQ_FIFO = 35, ///< Select ADC's IRQ_FIFO output
//     I2C0_IRQ = 36, ///< Select I2C0's IRQ output
//     I2C1_IRQ = 37, ///< Select I2C1's IRQ output
//     OTP_IRQ = 38, ///< Select OTP's IRQ output
//     TRNG_IRQ = 39, ///< Select TRNG's IRQ output
//     PROC0_IRQ_CTI = 40, ///< Select PROC0's IRQ_CTI output
//     PROC1_IRQ_CTI = 41, ///< Select PROC1's IRQ_CTI output
//     PLL_SYS_IRQ = 42, ///< Select PLL_SYS's IRQ output
//     PLL_USB_IRQ = 43, ///< Select PLL_USB's IRQ output
//     POWMAN_IRQ_POW = 44, ///< Select POWMAN's IRQ_POW output
//     POWMAN_IRQ_TIMER = 45, ///< Select POWMAN's IRQ_TIMER output
//     SPARE_IRQ_0 = 46, ///< Select SPARE IRQ 0
//     SPARE_IRQ_1 = 47, ///< Select SPARE IRQ 1
//     SPARE_IRQ_2 = 48, ///< Select SPARE IRQ 2
//     SPARE_IRQ_3 = 49, ///< Select SPARE IRQ 3
//     SPARE_IRQ_4 = 50, ///< Select SPARE IRQ 4
//     SPARE_IRQ_5 = 51, ///< Select SPARE IRQ 5
//     IRQ_COUNT
// } irq_num_t;


#define IRQ_BETWEEN(_a, _b) inst_num >= _a && inst_num <= _b

irq_type_t rp2_irq_num_to_type(inst_num_t inst_num) {
    if (IRQ_BETWEEN(TIMER0_IRQ_0, TIMER1_IRQ_3) || inst_num == SIO_IRQ_MTIMECMP) {
        return IRQ_TYPE_TIMER;
    } else if (IRQ_BETWEEN(PWM_IRQ_WRAP_0, PWM_IRQ_WRAP_1)) {
        return IRQ_TYPE_PWM;
    } else if (inst_num == USBCTRL_IRQ) {
        return IRQ_TYPE_USB;
    // } else if (inst_num == XIP_IRQ) {
    //     return IRQ_TYPE_XIP;
    } else if (IRQ_BETWEEN(PIO0_IRQ_0, PIO2_IRQ_1)) {
        return IRQ_TYPE_PIO;
    } else if (IRQ_BETWEEN(DMA_IRQ_0, DMA_IRQ_3)) {
        return IRQ_TYPE_DMA;
    } else if (IRQ_BETWEEN(IO_IRQ_BANK0, IO_IRQ_BANK0_NS)) {
        return IRQ_TYPE_GPIO; // TODO: ??
    } else if (IRQ_BETWEEN(IO_IRQ_QSPI, IO_IRQ_QSPI_NS)) {
        // these are also considered GPIO interrupts
        return IRQ_TYPE_QSPI; // TODO: how to handle r/w hardware
    } else if (IRQ_BETWEEN(SIO_IRQ_FIFO, SIO_IRQ_BELL_NS)) {
        // FIFO and doorbell are used for inter-process communication and triggering
        return IRQ_TYPE_PROC; // TODO: ??
    } else if (inst_num == CLOCKS_IRQ) {
        return IRQ_TYPE_CLOCK;
    } else if (IRQ_BETWEEN(SPI0_IRQ, SPI1_IRQ)) {
        return IRQ_TYPE_SPI;
    } else if (IRQ_BETWEEN(UART0_IRQ, UART1_IRQ)) {
        return IRQ_TYPE_UART;
    } else if (inst_num == ADC_IRQ_FIFO) {
        return IRQ_TYPE_ADC;
    } else if (IRQ_BETWEEN(I2C0_IRQ, I2C1_IRQ)) {
        return IRQ_TYPE_I2C;
    // } else if (inst_num == RTC_IRQ) {
    //     return IRQ_TYPE_RTC;
    } else if (IRQ_BETWEEN(RP2_USER_IRQ_MIN, RP2_USER_IRQ_MAX)) {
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
        return (inst_num_t)clampu32(DMA_IRQ_0 + sub_inst_num, DMA_IRQ_0, DMA_IRQ_3);
    } else if (irq_type == IRQ_TYPE_GPIO) {
        return IO_IRQ_BANK0;
    } else if (irq_type == IRQ_TYPE_I2C) {
        return (inst_num_t)clampu32(I2C0_IRQ + sub_inst_num, I2C0_IRQ, I2C1_IRQ);
    } else if (irq_type == IRQ_TYPE_PIO) {
        return (inst_num_t)clampu32(PIO0_IRQ_0 + sub_inst_num, PIO0_IRQ_0, PIO1_IRQ_1);
    } else if (irq_type == IRQ_TYPE_PWM) {
        if (sub_inst_num < 16) {
            return (inst_num_t)PWM_IRQ_WRAP_0;
        } else {
            return (inst_num_t)PWM_IRQ_WRAP_1;
        }
    } else if (irq_type == IRQ_TYPE_QSPI) {
        return (inst_num_t)IO_IRQ_QSPI;
    // } else if (irq_type == IRQ_TYPE_RTC) {
    //     return (inst_num_t)RTC_IRQ;
    } else if (irq_type == IRQ_TYPE_SPI) {
        return (inst_num_t)clampu32(SPI0_IRQ + sub_inst_num, SPI0_IRQ, SPI1_IRQ);
    } else if (irq_type == IRQ_TYPE_TIMER) {
        // TIMER0_IRQ_0 = 0, ///< Select TIMER0's IRQ 0 output
        // TIMER0_IRQ_1 = 1, ///< Select TIMER0's IRQ 1 output
        // TIMER0_IRQ_2 = 2, ///< Select TIMER0's IRQ 2 output
        // TIMER0_IRQ_3 = 3, ///< Select TIMER0's IRQ 3 output
        // TIMER1_IRQ_0 = 4, ///< Select TIMER1's IRQ 0 output
        // TIMER1_IRQ_1 = 5, ///< Select TIMER1's IRQ 1 output
        // TIMER1_IRQ_2 = 6, ///< Select TIMER1's IRQ 2 output
        // TIMER1_IRQ_3 = 7, /
        // there are 8 timers + the RISC-V platform timer (SIO_IRQ_MTIMECMP)
        if (sub_inst_num < 8) {
            return (inst_num_t)clampu32(TIMER0_IRQ_0 + sub_inst_num, TIMER0_IRQ_0, TIMER1_IRQ_3);
        } else {
            return (inst_num_t)SIO_IRQ_MTIMECMP;
        }
    } else if (irq_type == IRQ_TYPE_UART) {
        return (inst_num_t)clampu32(UART0_IRQ + sub_inst_num, UART0_IRQ, UART1_IRQ);
    } else if (irq_type == IRQ_TYPE_USB) {
        return (inst_num_t)USBCTRL_IRQ;
    // } else if (irq_type == IRQ_TYPE_XIP) {
    //     return (inst_num_t)XIP_IRQ;
    } else {
        return (inst_num_t)INST_NUM_INVALID;
    }
}

irq_mask_tr hal_irq_get_pending_mask() {
    return *nvic_hw->ispr;
}

irq_mask_tr hal_irq_get_enabled_mask() {
#if defined(__riscv)
    error(CODE_UNIMPLEMENTED, "hal_irq_get_enabled_mask not implemented for RISC-V on rp2350");
    // if (enabled) {
    //     hazard3_irqarray_clear(RVCSR_MEIFA_OFFSET, 2 * n, mask & 0xffffu);
    //     hazard3_irqarray_clear(RVCSR_MEIFA_OFFSET, 2 * n + 1, mask >> 16);
    //     hazard3_irqarray_set(RVCSR_MEIEA_OFFSET, 2 * n, mask & 0xffffu);
    //     hazard3_irqarray_set(RVCSR_MEIEA_OFFSET, 2 * n + 1, mask >> 16);
    // } else {
    //     hazard3_irqarray_clear(RVCSR_MEIEA_OFFSET, 2 * n, mask & 0xffffu);
    //     hazard3_irqarray_clear(RVCSR_MEIEA_OFFSET, 2 * n + 1, mask >> 16);
    // }
#else
    return *nvic_hw->icer;
#endif
}


static bool __irq_state_saved = false;
static volatile uint32_t __irq_iser_state = 0;

code_t hal_irq_disable_all() {
    if (__irq_state_saved) {
        return error(CODE_INVALID_STATE, "hal_irq_disable_all: irq state has already been saved, must call hal_irq_enable_all before calling hal_irq_disable_all again");
    }
    __irq_iser_state = *nvic_hw->iser; // save current state
    __irq_state_saved = true;
    *nvic_hw->iser = 0; // disable all interrupts
    return CODE_SUCCESS;
}

code_t hal_irq_enable_all() {
    if (!__irq_state_saved) {
        return error(CODE_INVALID_STATE, "hal_irq_enable_all: irq state was not previously saved by calling hal_irq_disable_all");
    }
    *nvic_hw->iser = __irq_iser_state; // restore previous state
    __irq_iser_state = 0;
    __irq_state_saved = false;
    return CODE_SUCCESS;
}


#endif
#endif
