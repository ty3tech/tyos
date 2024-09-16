#include "t3/modules/tests/snx4165_test/module.h"
#include "t3/ic/io/snx4165.h"
#include "t3/ic/io/snx4595.h"


snx4165_t snx4165;
snx4595_t snx4595;
len_t chain_len = 2;
time_base_t elapsed_time = 0;
time_base_t prev = 0;
byte_order_t byte_order = BYTE_ORDER_MSB;
bit_order_t bit_order = BIT_ORDER_LSB;

static void __init_comm() {
    // TODO: init comm components, messages, etc.
}


code_t snx4165_test_init() {
    // TODO: initialize any components, allocate any memory etc. that the module will need to run
    __init_comm();

    // pin1_out = board_claim_pin(sys.board, 26);
    // pin2_out = board_claim_pin(sys.board, 27);
    // io_pin_config_out(pin1_out, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    // io_pin_config_out(pin2_out, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    
    snx4165_init(&snx4165, SNx4165_MODE_PINS, chain_len, (snx4165_config_t) {
        .spi = NULL,
        .pins = {
            .sh_ld = board_claim_pin(sys.board, 14),
            .clk = board_claim_pin(sys.board, 15),
            .clk_inh = board_claim_pin(sys.board, 12),
            .qh = board_claim_pin(sys.board, 13),
        }
    });
    snx4165.byte_order = byte_order;
    snx4165.bit_order = bit_order;

    snx4595_init(&snx4595, SNx4595_MODE_PINS, chain_len, (snx4595_config_t) {
        .spi = NULL,
        .pins = {
            .rclk = board_claim_pin(sys.board, 26),
            // .srclk = board_claim_pin(sys.board, 27),
            .ser = board_claim_pin(sys.board, 2),
        }
    });
    snx4595.byte_order = byte_order;
    snx4595.bit_order = bit_order;
    
    return CODE_SUCCESS;
}

code_t snx4165_test_get_streams(stream_t **send, stream_t **recv) {
    // TODO: assign comm components to the provided stream refs
    *send = NULL;
    *recv = NULL;
    
    return CODE_UNIMPLEMENTED;
}

code_t snx4165_test_start() {
    // TODO: called on first frame when the module should start functioning
    return CODE_SUCCESS;
}

static byte_t b[2];
static uint16_t counter = 0;

code_t snx4165_test_update() {
    // TODO: called every frame while the module is still running
    static code_t result;
    
    prev = elapsed_time;
    elapsed_time += sys.clk.elapsed;

    snx4595_write(&snx4595, (byte_t *)&counter, chain_len);
    
    // if (elapsed_time > 2.0) {
    //     io_pin_toggle(pin1_out);
    //     io_pin_toggle(pin2_out);
    //     elapsed_time = 0;
    // } else if (prev < 1.0 && elapsed_time >= 1.0) {
    //     io_pin_toggle(pin1_out);
    // }
    
    result = snx4165_read(&snx4165, b, chain_len);

    // if (FAILURE) {
    //     return error(result, "snx4165 read failed");
    // }

    // if (pin1_in.is_active.get(&pin1_in)) {
    //     if (!pin1_was_active) {
    //         pin1_was_active = true;
    //         debug("pin1_in is active");
    //     }
    // } else {
    //     if (pin1_was_active) {
    //         pin1_was_active = false;
    //         debug("pin1_in is inactive");
    //     }
    // }

    // if (pin2_in.is_active.get(&pin2_in)) {
    //     if (!pin2_was_active) {
    //         pin2_was_active = true;
    //         debug("pin2_in is active");
    //     }
    // } else {
    //     if (pin2_was_active) {
    //         pin2_was_active = false;
    //         debug("pin2_in is inactive");
    //     }
    // }


    debug("write[%i] / read[%i]: 0b|%s", counter, *(uint16_t*)b, bin(b, (chain_len * 8), byte_order, bit_order));

    sleep_ms(10);

    counter++;
    
    return CODE_SUCCESS;
}

code_t snx4165_test_stop() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}