#include "snx4165.pio.h"
#include "snx4165_alt.pio.h"
#include "t3/rp2/snx4165.h"
#include "t3/rp2/core.h"
#include "t3/io/board.h"
#include "t3/sys/os.h"
#include "t3/rp2/board.h"



#if HAL_CAPS(PIO)
#if OS_CAPS(IC_SNx4165)

#include "hardware/pio.h"

code_t __load_pins(snx4165_t *self) {
    return error(CODE_UNIMPLEMENTED, "__load_pins: snx4165_pio single_shot is not implemented yet");
}
code_t __shift_pins(snx4165_t *self) {
    return error(CODE_UNIMPLEMENTED, "__shift_pins: snx4165_pio single_shot is not implemented yet");
}
bool __read_bit(snx4165_t *self) {
    error(CODE_UNIMPLEMENTED, "__read_bit: snx4165_pio single_shot is not implemented yet");
    return false;
}
code_t __end_read(snx4165_t *self) {
    return error(CODE_UNIMPLEMENTED, "__end_read: snx4165_pio single_shot is not implemented yet");
}

code_t __nop_load_pins(snx4165_t *self) {
    return error(CODE_INVALID_ACTION, "__nop_load_pins: snx4165_pio is configured to run continuously, load_pins is not supported in this mode");
}

code_t __nop_shift_pins(snx4165_t *self) {
    return error(CODE_INVALID_ACTION, "__nop_shift_pins: snx4165_pio is configured to run continuously, shift_pins is not supported in this mode");
}

bool __nop_read_bit(snx4165_t *self) {
    // no operation, just return false
    error(CODE_INVALID_ACTION, "__nop_read_bit: snx4165_pio is configured to run continuously, read_bit is not supported in this mode");
    return false;
}

code_t __nop_end_read(snx4165_t *self) {
    return error(CODE_INVALID_ACTION, "__nop_end_read: snx4165_pio is configured to run continuously, end_read is not supported in this mode");
}

code_t __snx4165_pio_read(snx4165_t *self, void *out_data, snx4_chain_len_t len) {
    validate(self != NULL);
    validate(len > 0 && len <= SNx4165_MAX_CHAIN_LEN);

    snx4165_pio_interface_t *iface = (snx4165_pio_interface_t *)self->interface.custom->impl;
    if (iface == NULL) {
        return error(CODE_INVALID_STATE, "__snx4165_pio_read: snx4165_pio_interface_t is NULL");
    }

    if (iface->pio_inst == NULL) {
        return error(CODE_INVALID_STATE, "__snx4165_pio_read: pio_inst is NULL");
    }

    if (out_data == NULL) {
        // if no output buffer is provided, we will use the shift_reg value cache
        out_data = self->value_cache;
    }
    // our local interface->value_cache is kept as up to date as possible, so we can just copy it to the output buffer
    MEMCPY(out_data, iface->value_cache, len * SNx4_PIN_CNT);
    
    return CODE_SUCCESS;
}

volatile static void __pio_irq_handler() {
    pio_inst_t *pio_inst;
    pio_interrupt_source_t src;

    pio_irq_handler_find_src(&pio_inst, &src, false);  // find the PIO instance and source of the interrupt
    if (pio_inst == NULL) {
        error(CODE_INVALID_STATE, "__pio_irq_handler: PIO instance is NULL");
        return;
    }
    snx4165_pio_interface_t *self = (snx4165_pio_interface_t *)pio_inst->impl;  // get the implementation from the PIO instance
    if (self == NULL) {
        error(CODE_INVALID_STATE, "__pio_irq_handler: snx4165_pio_interface_t is NULL");
        return;
    }
    
    irq_clear(PIO0_IRQ_0);  // clear the PIO interrupt in the NVIC
    hw_set_bits(&self->pio_inst->pio->irq, 1u);  // clear the interrupt flag

    uint32_t fifo_values[4];
    // since the max chain length is 4 (i think... should verify), we can ignore all
    // but the first value from the FIFO as this contains up to 32-bits of data
    code_t res = snx4165_pio_interface_read(self, fifo_values);
    if (res != CODE_SUCCESS) {
        if (res != CODE_NO_CHANGE) {
            error(res, "__pio_irq_handler: failed to read data from the FIFO");
        } else {
            warn("__pio_irq_handler: IRQ triggered but no data available in the FIFO");
        }
    } else {
        if (self->snx4165 != NULL) {
            // if we have a snx4165 instance, we can sync the data from the FIFO
            
            // the bytes are read in reverse order, so we need to reverse them
            // because the sn165 reads last bit first, there seems to be no combination of 
            // shift direction/bit reversal that will produce the correct order
            // so this way the bits are at least in the correct order and we just need to 
            // read the bytes in reverse order
            for (uint8_t i = 0; i < self->snx4165->chain_len; i++) {
                // update the snx4165 value cache with the read data
                byte_t bvalue = (fifo_values[0] >> ((3 - i) * 8)) & 0xff;  // shift the value to the right to get the next byte
                self->value_cache[i] = bvalue;
                self->snx4165->value_cache[i] = bvalue;
            }

            // TODO: shouldn't be able to call this from here but right now there's no otherway to trigger the sync
            __snx4165_sync_pin_values(self->snx4165);  // sync the pin values with the snx4165 value cache
        }
        
        event_emit(&self->on_changed, self, fifo_values);  // emit the on_changed event
    }
}

code_t snx4165_pio_interface_init(snx4165_pio_interface_t *self, snx4165_pio_interface_config_t *config) {
    validate(self != NULL);

    if (config == NULL) {
        config = &SNx4165_PIO_INTERFACE_CONFIG();
    }

    if (config->pio_inst == NULL) {
        try_fail(board_claim_available_pio_inst(sys.board, &config->pio_inst));
    }

    self->base.impl = self;
    self->pio_inst = config->pio_inst;

    if (config->base_pin != NULL) {
        // TODO: verify it is GPIO numbering we want
        config->base_pin_num = config->base_pin->pin_nums.gpio;
    }
    
    if (self->pio_inst == NULL) {
        try_fail(board_claim_available_pio_inst(sys.board, &self->pio_inst));
    }
    
    if (self->pio_inst == NULL) {
        return error(CODE_RESOURCE_UNAVAILABLE, "snx4165_pio_interface_init: no available PIO instance");
    }

    self->pio_inst->impl = self;  // set the implementation for the PIO instance
    self->snx4165 = config->snx4165;  // set the snx4165 instance if provided

    if (config->interfaces != NULL) {
        config->interfaces->custom = (snx4165_interface_t *)self;
        config->interfaces->mode = SNx4165_INTERFACE_MODE_CUSTOM;
    }

    self->base.read = &__snx4165_pio_read;

    if (config->single_shot) {
        self->base.load_pins = __load_pins;
        self->base.shift_pins = __shift_pins;
        self->base.read_bit = __read_bit;
        self->base.end_read = __end_read;
    } else {
        // program will run continuously in a loop, feed the data into the FIFO, and trigger an interrupt after each read operation.
        self->base.load_pins = __nop_load_pins;
        self->base.shift_pins = __nop_shift_pins;
        self->base.read_bit = __nop_read_bit;
        self->base.end_read = __nop_end_read;
        // self->offset = pio_add_program(self->pio_inst->pio, &snx4165_pio_program);

        irq_set_exclusive_handler(PIO0_IRQ_0, __pio_irq_handler);  // Set the exclusive handler for the PIO interrupt
        irq_set_enabled(PIO0_IRQ_0, true);  // Enable the PIO interrupt in the NVIC
        // irq_add_shared_handler(PIO0_IRQ_0, __pio_irq_handler, PICO_SHARED_IRQ_HANDLER_DEFAULT_ORDER_PRIORITY);  //Set the handler in the NVIC
        // pio_set_irq0_source_enabled(self->pio_inst->pio, pis_interrupt0, true);
        self->pio_inst->pio->inte0 = (PIO_IRQ0_INTE_SM0_BITS | PIO_IRQ0_INTE_SM1_BITS);  // enable the interrupt for the state machine
        // irq_add_shared_handler(PIO_INST_IRQ_NUM(self->pio_inst), __pio_irq_handler, PICO_SHARED_IRQ_HANDLER_DEFAULT_ORDER_PRIORITY);  //Set the handler in the NVIC
        
        // pio_set_irq0_source_enabled(
        //     self->pio_inst->pio, pio_rel_interrupt_source(pis_interrupt0,
        //     pio_rel_interrupt(SNx4165_PIO_IRQ_NUM, self->pio_inst->sm_inst_num)), true);
    }

    event_init(&self->on_changed);

    try_fail(snx4165_pio_init(self->pio_inst->pio, self->pio_inst->sm_inst_num, 
        self->offset, config->base_pin_num, config->chain_len, 
        config->shift_mask, config->pulse_mask, config->read_mask, config->shift_clk_hz));

    // pio_sm_clear_fifos(self->pio_inst->pio, self->pio_inst->sm_inst_num);  // clear the FIFOs before starting the state machine
        
    return CODE_SUCCESS;
}

code_t snx4165_pio_interface_read(snx4165_pio_interface_t *self, uint32_t value[4]) {
    uint count = pio_sm_get_rx_fifo_level(self->pio_inst->pio, self->pio_inst->sm_inst_num);
    
    if (count == 0) {
        // no data in the FIFO, return no change
        return CODE_NO_CHANGE;
    }

    for (uint i = 0; i < count; i++) {
        // read the data from the FIFO
        value[i] = pio_sm_get(self->pio_inst->pio, self->pio_inst->sm_inst_num);
    }

    pio_sm_clear_fifos(self->pio_inst->pio, self->pio_inst->sm_inst_num);  // clear the FIFOs before starting the state machine

    return CODE_SUCCESS;
}

code_t snx4165_pio_interface_stop(snx4165_pio_interface_t *self) {
    // TODO: implement stop functionality for loop mode
    return CODE_UNIMPLEMENTED;
}

// #include "hardware/clocks.h"

// code_t snx4165_pio_init(PIO pio, uint sm, uint offset, uint base_pin, slen_t chain_len, 
//     uint8_t shift_mask, uint8_t pulse_mask, uint8_t read_mask, uint32_t shift_clk_hz) {
//     validate(pio != NULL);
//     validate(sm < NUM_PIO_STATE_MACHINES);
//     validate(base_pin < PIO_MAX_PIN_COUNT);
//     validate(chain_len > 0 && chain_len <= SNx4165_MAX_CHAIN_LEN);
//     validate(shift_mask > 0 && shift_mask <= 4);
//     validate(pulse_mask > 0 && pulse_mask <= 4);
//     validate(read_mask > 0 && read_mask <= 4);
//     validate(shift_clk_hz >= SNx4165_MIN_CLK_HZ && shift_clk_hz <= SNx4165_MAX_CLK_HZ);

//     // default sh_ld pin to 1
// 	pio_sm_set_pins_with_mask(pio, sm, 0xff, shift_mask << base_pin);
//     // default clk pin to 1
// 	pio_sm_set_pins_with_mask(pio, sm, 0xff, pulse_mask << base_pin);
//     // default qh pin to 0
// 	pio_sm_set_pins_with_mask(pio, sm, 0x00, read_mask << base_pin);
    
//     // set shift/clk pins to output
//     pio_sm_set_pindirs_with_mask(pio, sm, 0xff, shift_mask << base_pin);
//     pio_sm_set_pindirs_with_mask(pio, sm, 0xff, pulse_mask << base_pin);
//     // set read pins to input
//     pio_sm_set_pindirs_with_mask(pio, sm, 0x00, read_mask << base_pin);
    
//     // init gpio pins as pio pins
// 	for (uint i = 0 ; i < 3; i++) {
// 		pio_gpio_init(pio, base_pin + i);
//     }

//     // TODO: determine which program to use based on the chain length
// 	// uint offset = pio_add_program(pio, &snx4165_pio_program);

// 	pio_sm_config c = snx4165_pio_program_get_default_config(offset);
    
//     // in pin(s) are set to the data pin QH
// 	sm_config_set_in_pins(&c, base_pin + read_mask);
//     // OUT shifts to left, no autopull
// 	sm_config_set_out_shift(&c, false, false, chain_len * SNx4165_PIN_COUNT);

//     // sideset pin is the clk
//     sm_config_set_sideset_pins(&c, base_pin + pulse_mask);	   // pins to use in SIDE instr
//     // set pin is sh_ld
// 	sm_config_set_set_pins(&c, base_pin + shift_mask, 1);   // pins to use in SET instr

// 	float div = (float)clock_get_hz(clk_sys) / (shift_clk_hz * 2);
// 	sm_config_set_clkdiv(&c, div);
// 	pio_sm_init(pio, sm, offset, &c);
// 	pio_sm_clear_fifos(pio, sm);
// 	pio_sm_set_enabled(pio, sm, true);
// }

#endif
#endif
