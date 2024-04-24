#include "t3/hal/core.h"
#include "t3/io/board.h"
#include "t3/time.h"
#include "t3/io/pins.h"
#include "t3/log.h"
#include "t3/sys/modules.h"
#include "t3/sys/os.h"

#include <pico/stdio.h>
#include <pico/stdlib.h>

static module_t *module;

void __set_pins(bool value) {
    for (int i = 12; i < 18; i++) {
        sys.board->gpio[i].value.set(&sys.board->gpio[i], value);
    }

    sleep(1, TIME_PREC_S);
}

int main(void) {
    sys_init();


    // debug("resetting pins");
    // __set_pins(false);
    // __set_pins(true);
    // __set_pins(false);


    debug("loading module");
    module = module_load();
    module_init(module, &sys);

    debug("entering main loop");

    module_start(module);
    sys.state = OS_STATE_RUNNING;

    while (sys.state == OS_STATE_RUNNING)
    {
        os_update();
        module_update(module);
    }

    sys.state = OS_STATE_STOPPING;

    sys.state = OS_STATE_STOPPED;

    return 0;
}

