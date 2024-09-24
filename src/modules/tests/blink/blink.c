#include "t3/modules/tests/blink/module.h"
#include "t3/time.h"



static time_base_t elapsed = 0;
static bool is_on = false;


code_t blink_get_streams(stream_t **send, stream_t **recv) {
    return CODE_UNIMPLEMENTED;
}

code_t blink_init() {
    blink_mod.blink_pin = gpio_ctrl_claim_pin(&sys.board->gpio, BLINK_PIN_LED);

    validate(blink_mod.blink_pin != NULL);

    return CODE_SUCCESS;
}

code_t blink_start() {
    validate(blink_mod.blink_pin != NULL);

    return CODE_SUCCESS;
}


code_t blink_update() {
    validate(blink_mod.blink_pin != NULL);

    elapsed += sys.clk.elapsed;

    if (time_convert(elapsed, sys.clk.prec, TIME_PREC_MS) > BLINK_INTERVAL_MS) {
        io_pin_toggle(blink_mod.blink_pin);
        // blink_mod.blink_pin->value.set(blink_mod.blink_pin, is_on);
        // is_on = !is_on;
        debug("is_on=%i", blink_mod.blink_pin->last_value);
    }
    
    return CODE_SUCCESS;
}


code_t blink_stop() {
    gpio_ctrl_release_pin(&sys.board->gpio, blink_mod.blink_pin);
    
    return CODE_SUCCESS;
}

