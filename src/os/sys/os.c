#include "t3/sys/os.h"

sys_t sys;


void sys_init() {
    debug("initializing system");

    stopwatch_init(&sys.clk, TIME_PREC_US, true);
    sys.state = OS_STATE_STARTING;
    hal_sys_init();

#ifdef T3_MOD_CORE_LOG
    debug("initializing log");
    log_init(true, &sys.clk, NULL);
#endif

    debug("initializing board");
    sys.board = board_create();
}

void os_update() {
    stopwatch_update(&sys.clk);
}