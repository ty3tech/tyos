#include "t3/core.h"
#include "t3/log.h"
#include "t3/sys/os.h"
#include "t3/sys/modules.h"

sys_t sys;

code_t __load_modules() {
    debug("loading core module");
    module_t *module = module_load();

    if (module == NULL) {
        raise_error_msg("failed to load core module");
        sys.modules = NULL;
        return -1;
    } 

    // TODO: support for multiple modules?
    sys.modules = module;
    module_init(module, &sys);

    stream_t *comm_send, *comm_receive;
    code_t code = module_get_comm_streams(module, &comm_send, &comm_receive);

    if (code != CODE_SUCCESS) {
        raise_error_msgf("failed to get comm streams from module with code: %i", code);
    } else {
        sys_comm_init(&sys.comm, comm_send, comm_receive);
    }

    return code;
}

code_t sys_init() {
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

    return __load_modules();
}

void os_update() {
    time_base_t before = sys.clk.total_elapsed;
    stopwatch_update(&sys.clk);

    if (sys.clk.total_elapsed == before) {
        raise_error_msgf("sysclk did not update from %lf ticks!", before);
    }
}

__attribute__((weak)) void handle_code(code_t code) {
    if (code != CODE_SUCCESS) {
        // TODO: fatal error handling, break into debugger/loop, analyze stack and registers, etc.
        raise_error_msgf("receive non-success code: %i", code);
    }
}