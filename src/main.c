#include "t3/hal/core.h"
#include "t3/io/board.h"
#include "t3/time.h"
#include "t3/io/pins.h"
#include "t3/log.h"
#include "t3/sys/modules.h"

// #include PLUGINS_ENABLED


// static io_pin_t pb12;
// static stm_board_t board;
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

    debug("initializing board");
    board = board_create();

    debug("loading module");
    module = module_load(board);

    debug("starting module");
    module->start(module);
    // io_pin_t *p12 = board_get_pin(board, 12);

    // bool is_on = false;

    // debug("entering main loop");

    // while (1)
    // {
    //     sleep(100, TIME_PREC_MS);

    //     io_pin_set_value(p12, is_on);

    //     is_on = !is_on;

    //     debug("is_on=%i", is_on);
    // }

    return 0;
}

