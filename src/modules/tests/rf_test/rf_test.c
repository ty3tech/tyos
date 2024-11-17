#include "t3/modules/rf_test/module.h"
#include "t3/io/rf.h"
#include "t3/io/board.h"
#include "t3/core/time.h"


#define TX_RESEND_DELAY_US 200
#define TX_INTERVAL_SEC 3

static rf_tx_t __tx;
static rf_rx_t __rx;
static async_alarm_t __tx_alarm;
static id32_t __code = 0x123456;
static bool __tx_frame = false;

static void __init_comm() {
    // TODO: init comm components, messages, etc.
}

static void __tx_send_code() {
    debug("sending code 0x%x with %d repeats", __code, __tx.repeat);
    rf_tx_send_code(&__tx, __code, 32);
    __code++;
}

static void *__on_tx_complete(event_t *event, void *sender, void *args, void *state) {
    // debug("tx finished, rescheduling");
    // __tx_send_code();
    // async_alarm_set(&__tx_alarm, to_ticks(3, TIME_PREC_S));
}

static void *__on_rx_code(event_t *event, void *sender, void *args, void *state) {
    rf_rx_t *rx = (rf_rx_t*)sender;
    rf_code_t code = *(rf_code_t*)args;
    debug("rx code: %x", code);
    return NULL;
}



static ticks_t __on_tx_code(async_alarm_t *alarm) {
    __tx_frame = true;
    return 0;
    // return to_ticks(TX_INTERVAL_SEC, TIME_PREC_S);
}

static code_t __proc1_loop(proc_t *proc) {
    io_pin_t *rx_pin = board_claim_pin(sys.board, 16);
    rf_rx_init(&__rx, rx_pin, 60, rf_proto(0));
    rf_rx_begin(&__rx);

    event_subscribe(&__rx.on_receive, __on_rx_code, NULL);

    while (1) {
        proc_sleep(proc, 1);
    }

    return CODE_SUCCESS;
}

proc_t __proc1 = {0};

code_t rf_test_init() {
    // TODO: initialize any components, allocate any memory etc. that the module will need to run
    __init_comm();

    proc_init(&__proc1, 0, 1, NULL, __proc1_loop, NULL, NULL);
    
    io_pin_t *tx_pin = board_claim_pin(sys.board, 15);
    rf_tx_init(&__tx, tx_pin, rf_proto(0), 10);

    event_subscribe(&__tx.on_send, __on_tx_complete, NULL);

    // async_alarm_init(&__tx_alarm, __on_tx_code, &__tx);
    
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
    proc_run_async(&__proc1);
    
    // async_alarm_set(&__tx_alarm, to_ticks(1, TIME_PREC_S));
        // __tx_send_code();
    
    return CODE_SUCCESS;
}

ticks_t last_tx = 0;
slen_t last_bit = 0;

code_t rf_test_update() {
    // TODO: called every frame while the module is still running
    if (!__tx_frame && get_ticks() - last_tx > 500000) {
        __tx_frame = true;
        __tx_send_code();
        last_bit = __tx.__bit;
        last_tx = get_ticks();
    } else {
        if (get_ticks() - last_tx > 5000000) {
            last_tx = get_ticks();
            __tx_send_code();
        }

        // if (get_ticks() - last_tx > 1000000) {
        //     if (__tx.__bit > 0 && __tx.__bit == last_bit) {
        //         debug("tx is stuck on bit %i ", __tx.__bit);
        //         // __tx_send_code();
        //     }
        //     last_tx = get_ticks();
        //     last_bit = __tx.__bit;
        // }
    }
    
    return CODE_SUCCESS;
}

code_t rf_test_stop() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}