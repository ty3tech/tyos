#include "t3/modules/tests/blink/module.h"
#include "t3/time.h"


code_t blink_start() {
    bool is_on = false;

    debug("entering main loop");

    while (blink_mod.base.state == MOD_STATE_RUNNING)
    {
        sleep_time(500, TIME_PREC_MS);

        blink_mod.blink_pin->value.set(blink_mod.blink_pin, is_on);

        is_on = !is_on;

        debug("is_on=%i", is_on);
    }

    blink_mod.base.state = MOD_STATE_HALTED;
}

code_t blink_stop() {

}

code_t blink_get_streams(stream_t **send, stream_t **recv) {
}

code_t blink_update() {
}

code_t blink_init() {

}