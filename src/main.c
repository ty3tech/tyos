#include "t3/hal/core.h"
#include "t3/io/board.h"
#include "t3/time.h"
#include "t3/io/pins.h"
#include "t3/log.h"
#include "t3/sys/modules.h"
#include "t3/sys/os.h"

sys_t sys;
static board_t *board;
static module_t *module;
static stopwatch_t sysclk;

int main(void) {
// #ifdef SEMIHOSTING
//   	initialise_monitor_handles();
// #endif
    debug("initializing system");
    hal_sys_init();

    log_init(true, &sysclk, NULL);

    stopwatch_init(&sys.clk, TIME_PREC_US, true);

    debug("initializing board");
    sys.board = board_create();

    debug("loading module");
    module = module_load();
    module_init(module, &sys);

    debug("entering main loop");

    module_start(module);
    sys.state = OS_STATE_RUNNING;

    while (sys.state == OS_STATE_RUNNING)
    {
        module_update(module);
        sleep(100, TIME_PREC_MS);
    }

    sys.state = OS_STATE_STOPPING;

    sys.state = OS_STATE_STOPPED;

    return 0;
}

