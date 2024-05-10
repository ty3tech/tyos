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

code_t main_init(proc_t *proc) {
    module = sys.modules;

    module_start(module);
    sys.state = OS_STATE_RUNNING;

    debug("entering main loop");

    return CODE_SUCCESS;
}

code_t main_update(proc_t *proc) {
    os_update();
    module_update(module);

    return CODE_SUCCESS;
}

code_t main_exit(proc_t *proc) {
    sys.state = OS_STATE_STOPPING;

    sys.state = OS_STATE_STOPPED;

    return CODE_SUCCESS;
}

int main(void *args) {
    for (int i = 0; i < 1000000; i++) {
        // waiting for debugger to attach to core1
        nop();
    }
    return sys_init(&main_init, &main_update);
    // module = sys.modules;

    // module_start(module);
    // sys.state = OS_STATE_RUNNING;

    // debug("entering main loop");

    // while (sys.state == OS_STATE_RUNNING) {
    //     main_update();
    // }

    // sys.state = OS_STATE_STOPPING;

    // sys.state = OS_STATE_STOPPED;

    // return main_proc.retval;
}
