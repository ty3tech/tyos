#include "t3/hal/core.h"
#include "t3/io/board.h"
#include "t3/time.h"
#include "t3/io/pins.h"
#include "t3/log.h"
#include "t3/sys/modules.h"
#include "t3/sys/os.h"

static module_t *module;

int main(void) {
// #ifdef SEMIHOSTING
//   	initialise_monitor_handles();
// #endif
    sys_init();

    // log_init(true, &sysclk, NULL);

    // stopwatch_init(&sys.clk, TIME_PREC_US, true);

    // sys.board = board_create();

    debug("loading module");
    module = module_load();
    module_init(module, &sys);

    debug("entering main loop");

    module_start(module);
    sys.state = OS_STATE_RUNNING;

    while (sys.state == OS_STATE_RUNNING)
    {
        os_update();
        // stopwatch_update(&sys.clk);
        module_update(module);
        // sleep(100, TIME_PREC_MS);
    }

    sys.state = OS_STATE_STOPPING;

    sys.state = OS_STATE_STOPPED;

    return 0;
}

