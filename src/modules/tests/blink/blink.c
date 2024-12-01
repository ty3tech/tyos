#include "t3/modules/tests/blink/module.h"
#include "t3/core/time.h"



static time_base_t elapsed = 0;
static bool is_internal_led = false;


code_t blink_get_streams(stream_t **send, stream_t **recv) {
    return CODE_UNIMPLEMENTED;
}

code_t blink_init() {
    blink_mod.blink_pin = gpio_ctrl_claim_pin(&sys.board->gpio, BLINK_PIN_LED);
    validate(blink_mod.blink_pin != NULL);

    if (is_internal_led) {
        io_pin_config_in(blink_mod.blink_pin, IO_PIN_FUNC_GPIO, IO_PULL_UP, true);
    }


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
        if (is_internal_led) {
            io_pull_t pull = blink_mod.blink_pin->pull.get(blink_mod.blink_pin);
            
            if (pull > 0) {
                blink_mod.blink_pin->pull.set(blink_mod.blink_pin, IO_PULL_DOWN);
            } else {
                blink_mod.blink_pin->pull.set(blink_mod.blink_pin, IO_PULL_UP);
            }

            pull = blink_mod.blink_pin->pull.get(blink_mod.blink_pin);

#if BLINK_LOG
            debug("GPIO["INT32_FMT"]: is_on="INT32_FMT, blink_mod.blink_pin->pin_num, pull == IO_PULL_UP);
#endif
        } else {
            io_pin_toggle(blink_mod.blink_pin);
#if BLINK_LOG
            debug("GPIO["INT32_FMT"]: is_on="INT32_FMT, blink_mod.blink_pin->pin_num, blink_mod.blink_pin->last_value);
#endif
        }

        elapsed = 0;
    }
    
    return CODE_SUCCESS;
}


code_t blink_stop() {
    gpio_ctrl_release_pin(&sys.board->gpio, blink_mod.blink_pin);
    
    return CODE_SUCCESS;
}

