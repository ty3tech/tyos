#include "t3/modules/rf_test/module.h"
#include "t3/io/rf.h"
#include "t3/io/board.h"

rf_tx_t tx;
rf_rx_t rx;

static void __init_comm() {
    // TODO: init comm components, messages, etc.
}

static void *__on_rx_code(event_t *event, void *sender, void *args, void *state) {
    rf_rx_t *rx = (rf_rx_t*)sender;
    rf_code_t code = *(rf_code_t*)args;
    debug("rx code: %x", code);
    return NULL;

}


code_t rf_test_init() {
    // TODO: initialize any components, allocate any memory etc. that the module will need to run
    __init_comm();

    io_pin_t *tx_pin = board_claim_pin(sys.board, 15);
    io_pin_t *rx_pin = board_claim_pin(sys.board, 16);
    rf_tx_init(&tx, tx_pin, rf_proto(0), 10);
    rf_rx_init(&rx, rx_pin, 60, rf_proto(0));

    
    return CODE_SUCCESS;
}

code_t rf_test_get_streams(stream_t **send, stream_t **recv) {
    // TODO: assign comm components to the provided stream refs
    send = NULL;
    recv = NULL;
    
    return CODE_SUCCESS;
}

code_t rf_test_start() {
    // TODO: called on first frame when the module should start functioning
    rf_rx_begin(&rx);
    
    return CODE_SUCCESS;
}

ticks_t last_tx = 0;

code_t rf_test_update() {
    // TODO: called every frame while the module is still running
    if (sys.clk.ticks - last_tx > 2000) {
        rf_tx_send_code(&tx, 0x12345678, 32);
        last_tx = sys.clk.ticks;
    }
    
    return CODE_SUCCESS;
}

code_t rf_test_stop() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}