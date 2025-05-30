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

code_t pio_irq_handler_find_src(pio_inst_t **out_inst, pio_interrupt_source_t *out_src, bool is_rel) {
    validatec(out_inst != NULL, CODE_NULL_REF);
    validatec(out_src != NULL, CODE_NULL_REF);

    for (slen_t ip = 0; ip < NUM_PIOS; ip++) {
        pio_inst_t *inst = &board_inst.pio.instances[ip * NUM_PIO_STATE_MACHINES];

        for (slen_t iq = 0; iq < 2; iq++) {
            // the ints registers are 3 32bit words apart (96 bits total)
            uint8_t irq_bits = *(&inst->pio->ints0 + (iq * 96)) >> 8;

            for (slen_t ir = 0; ir < 8; ir++) {
                if ((irq_bits & 1) > 0) {
                    *out_src = 8 + ir;
                    // TODO: figure out how this is supposed to work... there are 2
                    // PIO IRQ's shared between all PIO instances/sm's, and 8 virtual
                    // interrupts for each IRS... which adds up to more than the total
                    // number of state machines (12 for RP2350, 8 for RP2040)
                    // so this logic is probably not correct and needs to be adjusted
                    if (ir > 3) {
                        if (ip < 2) {
                            // for now if we get an interrupt source > 4, we move to the next PIO instance
                            ip++;
                        }
                        
                        ir = 3;
                    }
                    *out_inst = &board_inst.pio.instances[(ip * NUM_PIO_STATE_MACHINES) + ir];
                    return CODE_SUCCESS; // found a source
                }
                irq_bits >>= 1; // shift right to check the next bit
            }
        }
    }

    return CODE_NOT_FOUND;
}

code_t __pio_irq_handler_find_src(pio_inst_t **inst, pio_interrupt_source_t *src, bool is_rel) {
    for (slen_t i = 0; i < NUM_PIO_INSTANCES; i++) {
        for (slen_t ir = 0; ir < 8; ir++) {
            sindex_t ix = pio_sm_from_interrupt(board_inst.pio.instances[i * NUM_PIO_STATE_MACHINES].pio->irq, ir, is_rel);

            if (ix >= 0 && ix < NUM_PIO_STATE_MACHINES) {
                if (is_rel) {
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
                } else {
                    // For absolute interrupts, we can directly map the irq_val to the state machine
                    if (ir < 8) {
                        pio_interrupt_source_t isrc = (pio_interrupt_source_t)(1 << ir);
                        if (src != NULL) {
                            *src = isrc;
                        }
                        if (inst != NULL) {
                            *inst = &board_inst.pio.instances[i / NUM_PIO_STATE_MACHINES];
                        }

                        return CODE_SUCCESS;
                    }
                }
            } else {

            }
        }
    }

    return CODE_NOT_FOUND;
}

#endif