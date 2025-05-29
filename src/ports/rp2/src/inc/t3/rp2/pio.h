#pragma once


#include "t3/rp2/core.h"


#if HAL_CAPS(PIO)

#include "hardware/pio.h"

#define NUM_PIO_INSTANCES (NUM_PIOS * NUM_PIO_STATE_MACHINES)

// PIO0_IRQ_0 = 15, ///< Select PIO0's IRQ 0 output
// PIO0_IRQ_1 = 16, ///< Select PIO0's IRQ 1 output
// PIO1_IRQ_0 = 17, ///< Select PIO1's IRQ 0 output
// PIO1_IRQ_1 = 18, ///< Select PIO1's IRQ 1 output
// PIO2_IRQ_0 = 19, ///< Select PIO2's IRQ 0 output
// PIO2_IRQ_1 = 20, ///< Select PIO2's IRQ 1 output
#define PIO_INST_IRQ_NUM(_pio_inst) \
    PIO_IRQ_NUM(_pio_inst->pio, (_pio_inst->sm_inst_num / 2))
// PIO0_IRQ_0 + (_pio_inst->pio_inst_num * 2) + (_pio_inst->sm_inst_num / 2)


#if __RP2350__
#define PIO_MAX_PIN_COUNT 30
#elif __RP2040__
#define PIO_MAX_PIN_COUNT 32
#else
#error "Unsupported RP2 platform"
#endif

typedef struct {
    PIO pio;
    inst_num_t pio_inst_num;
    inst_num_t sm_inst_num;
    impl_t impl; // optional implementation for custom PIO functionality
} pio_inst_t;

typedef struct {
    hw_claims_t claims;
    pio_inst_t instances[NUM_PIO_INSTANCES];
} pio_ctrl_t;


// void pio_inst_init(pio_inst_t *self, PIO pio, inst_num_t pio_inst_num, inst_num_t sm_inst_num);
void pio_ctrl_init(pio_ctrl_t *self);

// https://community.element14.com/products/raspberry-pi/b/blog/posts/handle-raspberry-pico-pio-interrupts-in-c

// 10 (REL): the state machine ID (0…3) is added to the IRQ flag index, by way of
// modulo-4 addition on the two LSBs
sindex_t pio_rel_interrupt(const uint32_t ir, const uint sm);
pio_interrupt_source_t pio_rel_interrupt_source(const pio_interrupt_source_t is, const uint32_t ir);
sindex_t pio_sm_from_interrupt(const uint32_t irq_val, const uint32_t ir, bool is_rel);
code_t pio_irq_handler_find_src(pio_inst_t **inst, pio_interrupt_source_t *src, bool is_rel);

#endif