#include "t3/sys/os.h"
#include "t3/log.h"

sys_t sys;


void sys_init() {
    // debug("initializing system");

    sys.state = OS_STATE_STARTING;
    hal_sys_init();
    hal_time_init();

    stopwatch_init(&sys.clk, TIME_PREC_US, true);

#ifdef T3_MOD_CORE_LOG
    // debug("initializing log");
    log_init(true, &sys.clk, NULL);
#endif

    debug("initializing board");
    sys.board = board_create();
}

void os_update() {
    time_base_t before = sys.clk.total_elapsed;
    stopwatch_update(&sys.clk);

    if (sys.clk.total_elapsed == before) {
        raise_error_msgf("sysclk did not update from %lf ticks!", before);
    }
}