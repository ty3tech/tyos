#include "t3/modules/tests/snx4165_test/module.h"
#include "t3/ic/io/snx4165.h"


snx4165_t snx4165;
io_pin_t *test_pin1;
io_pin_t *test_pin2;
len_t chain_len = 2;
time_base_t elapsed_time = 0;
time_base_t prev = 0;

static void __init_comm() {
    // TODO: init comm components, messages, etc.
}


code_t snx4165_test_init() {
    // TODO: initialize any components, allocate any memory etc. that the module will need to run
    __init_comm();

    test_pin1 = board_claim_pin(sys.board, 26);
    test_pin2 = board_claim_pin(sys.board, 27);
    io_pin_config_out(test_pin1, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    io_pin_config_out(test_pin2, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    
    snx4165_init(&snx4165, SNx4165_MODE_PINS, chain_len, (snx4165_config_t) {
        .spi = NULL,
        .pins = {
            .sh_ld = board_claim_pin(sys.board, 14),
            .clk = board_claim_pin(sys.board, 15),
            .clk_inh = board_claim_pin(sys.board, 12),
            .qh = board_claim_pin(sys.board, 13),
        }
    });
    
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

code_t snx4165_test_update() {
    // TODO: called every frame while the module is still running
    static code_t result;
    
    prev = elapsed_time;
    elapsed_time += sys.clk.elapsed;

    
    if (elapsed_time > 2.0) {
        io_pin_toggle(test_pin1);
        io_pin_toggle(test_pin2);
        elapsed_time = 0;
    } else if (prev < 1.0 && elapsed_time >= 1.0) {
        io_pin_toggle(test_pin1);
    }
    
    result = snx4165_read(&snx4165, b, chain_len);

    if (FAILURE) {
        return error(result, "snx4165 read failed");
    }

    debug("snx4165 byte: 0b|%s", bin(b, (chain_len * 8), BIT_ORDER_LSB));

    sleep_ms(10);
    
    return CODE_SUCCESS;
}

code_t snx4165_test_stop() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}