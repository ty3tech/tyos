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

int64_t initialize(alarm_id_t id, void *state) {
    debug("alarm did the thing!");

    return 1000000;
}

int main(void) {
// #ifdef SEMIHOSTING
//   	initialise_monitor_handles();
// #endif
    sys_init();

    // alarm_id_t timer_id = add_alarm_in_us(1000, &initialize, NULL, false);

    // log_init(true, &sysclk, NULL);

    // stopwatch_init(&sys.clk, TIME_PREC_US, true);

    // sys.board = board_create();

    debug("loading module");
    module = module_load();
    module_init(module, &sys);

    debug("entering main loop");

    debug("code changes applied");

    module_start(module);
    sys.state = OS_STATE_RUNNING;

    while (1)
    {
        os_update();
        module_update(module);
    }

    sys.state = OS_STATE_STOPPING;

    sys.state = OS_STATE_STOPPED;

    return 0;
}

