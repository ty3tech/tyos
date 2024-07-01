#include "ids.h"
#include "common.h"
#include "t3/hal/core.h"
#include "t3/io/board.h"
#include "t3/time.h"
#include "t3/io/pins.h"
#include "t3/log.h"
#include "t3/sys/modules.h"
#include "t3/sys/os.h"
#include "t3/sys/comm.h"



// static module_t *__module;
// static proc_t *__main_proc;


// code_t main_init(proc_t *proc) {
//     __main_proc = proc;
//     __module = sys.modules;
//     indent(1);
//     module_start(__module);
//     sys.state = OS_STATE_RUNNING;
//     indent(-1);

//     return CODE_SUCCESS;
// }

// code_t main_update(proc_t *proc) {
//     if (sys.state == OS_STATE_PAUSED) {
//         nop();
//     } else if (sys.state == OS_STATE_SLEEPING) {
//         sleep_ticks(100);
//     } else {
//         os_begin_frame();
//         syscomm_update(&sys.comm);
//         module_update(__module);

//         os_end_frame();
//     }
// }

code_t main_exit(proc_t *proc) {
    sys.state = OS_STATE_STOPPING;

    sys.state = OS_STATE_STOPPED;

    return CODE_SUCCESS;
}

volatile void wait_for_os_exit() {
    sleep_ms(1000);
}

int main(void *args) {
    code_t result = os_init(main_exit);
    

    if (result != CODE_SUCCESS) {
        error(result, "failed to initialize system");
        return result;
    }

    debug("entering main loop");

#if CFG_SYS_SYSTICK_ENABLED
    // TODO: any way to do a sleep that can be interrupted (on exit)?
    while (sys.state < OS_STATE_STOPPING) {
        wait_for_os_exit();
    }
#endif

    return result;
}
