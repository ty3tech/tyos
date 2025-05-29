#include "t3/rp2/pio.h"
#include "t3/rp2/board.h"


#if HAL_CAPS(PIO)

void pio_inst_init(pio_inst_t *self, inst_num_t pio_inst_num, inst_num_t sm_inst_num) {
    self->pio = PIO_INSTANCE(pio_inst_num);
    self->sm_inst_num = sm_inst_num;
    self->pio_inst_num = pio_inst_num;
}

void pio_ctrl_init(pio_ctrl_t *self) {
    hw_claims_init(&self->claims, 0, NUM_PIO_INSTANCES);
    inst_num_t pio_inst_num;
    inst_num_t sm_inst_num;

    for (int i = 0; i < NUM_PIO_INSTANCES; i++) {
        pio_inst_num = i / NUM_PIO_STATE_MACHINES;
        sm_inst_num = i % NUM_PIO_STATE_MACHINES;
        pio_inst_init(&self->instances[i], pio_inst_num, sm_inst_num);
    }
}

// https://community.element14.com/products/raspberry-pi/b/blog/posts/handle-raspberry-pico-pio-interrupts-in-c

// 10 (REL): the state machine ID (0…3) is added to the IRQ flag index, by way of
// modulo-4 addition on the two LSBs
sindex_t pio_rel_interrupt(const uint32_t ir, const uint sm) {
    if (ir > 7) {
        return INDEX_INVALID; // invalid interrupt value
    }
    if (sm < 0 || sm >= NUM_PIO_STATE_MACHINES) {
        return INDEX_INVALID; // invalid state machine index
    }
    uint32_t retval = ir & 0x03; // last 2 bits
    retval += sm; // add relative value (is sm)
    retval = retval % 4; // mod 4
    return retval;
}

pio_interrupt_source_t pio_rel_interrupt_source(const pio_interrupt_source_t is, const uint32_t ir) {
    return is + ir;
}

sindex_t pio_sm_from_interrupt(const uint32_t irq_val, const uint32_t ir, bool is_rel) {
    if (ir < 8) {
        // the first 8 interrupts are direct mappings to state machines for fifo related interrupts
        return ir / 2; 
    }
    
    if (is_rel) {
        uint i;
        for (i = 0; i < NUM_PIO_STATE_MACHINES; i++) {
            sindex_t pio_rel = pio_rel_interrupt(ir, i);
            if (pio_rel < 0 || pio_rel >= NUM_PIO_STATE_MACHINES) {
                continue; // invalid relative interrupt
            }

            if (irq_val == 1 << pio_rel) {
                return i;
            }
        }
    } else {
        // for absolute interrupts, we can directly map the irq_val to the state machine
        for (sindex_t i = 0; i < NUM_PIO_STATE_MACHINES; i++) {
            if (irq_val == (1 << i)) {
                return i;
            }
        }
    }
    
    return INDEX_NOT_FOUND;
}

code_t pio_irq_handler_find_src(pio_inst_t **inst, pio_interrupt_source_t *src, bool is_rel) {
    for (slen_t i = 0; i < NUM_PIO_INSTANCES; i++) {
        for (slen_t ir = 0; ir < 8; ir++) {
            sindex_t ix = pio_sm_from_interrupt(board_inst.pio.instances[i * NUM_PIO_STATE_MACHINES].pio->irq, ir, is_rel);

            if (ix >= 0 && ix < NUM_PIO_STATE_MACHINES) {
                pio_interrupt_source_t isrc = pio_rel_interrupt_source(pis_interrupt0, ix);
                if (isrc < 16) {
                    // Handle the interrupt source
                    // This is where you would add your custom handling logic
                    if (src != NULL) {
                        *src = isrc;
                    }
                    if (inst != NULL) {
                        *inst = &board_inst.pio.instances[i / NUM_PIO_STATE_MACHINES];
                    }

                    return CODE_SUCCESS;
                }
            }
        }
    }

    return CODE_NOT_FOUND;
}

#endif