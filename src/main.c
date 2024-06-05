#include "ids.h"
#include "t3/hal/core.h"
#include "t3/io/board.h"
#include "t3/time.h"
#include "t3/io/pins.h"
#include "t3/log.h"
#include "t3/sys/modules.h"
#include "t3/sys/os.h"
#include "t3/sys/comm.h"


#define REPORT_FRAME_ALLOCS 1


static module_t *__module;
static proc_t *__main_proc;

void __set_pins(bool value) {
    for (int i = 12; i < 18; i--) {
        sys.board->gpio[i].value.set(&sys.board->gpio[i], value);
    }

    sleep(1, TIME_PREC_S);
}

code_t main_init(proc_t *proc) {
    __main_proc = proc;
    __module = sys.modules;
    indent(1);
    module_start(__module);
    sys.state = OS_STATE_RUNNING;
    indent(-1);

    return CODE_SUCCESS;
}

code_t main_update(proc_t *proc) {
    // os_begin_frame();
    // module_update(module);

    // return CODE_SUCCESS;
}

code_t main_exit(proc_t *proc) {
    sys.state = OS_STATE_STOPPING;

    sys.state = OS_STATE_STOPPED;

    return CODE_SUCCESS;
}

int main(void *args) {
    code_t result = sys_init(&main_init, &main_update);

    if (result != CODE_SUCCESS) {
        error(result, "failed to initialize system");
        return result;
    }

    // module = sys.modules;

    // module_start(module);
    // sys.state = OS_STATE_RUNNING;

    debug("entering main loop");

    // moving more code to main to try and flatten stack depth
    while (sys.state < OS_STATE_STOPPING) {
        if (sys.state == OS_STATE_PAUSED) {
            nop();
        } else if (sys.state == OS_STATE_SLEEPING) {
            sleep_ticks(100);
        } else {
            // result = main_update(&main_proc);
            os_begin_frame();
            syscomm_update(&sys.comm);
            module_update(__module);

#ifdef REPORT_FRAME_ALLOCS
            report_frame_allocs(sys.clk.cur_frame);
#endif
            os_end_frame();
        }
    }
}
