#include "ids.h"
#include "t3_common.h"
#include "t3/hal/core.h"
#include "t3/io/board.h"
#include "t3/core/time.h"
#include "t3/io/pins.h"
#include "t3/core/log.h"
#include "t3/sys/modules.h"
#include "t3/sys/kernel.h"
#include "t3/sys/comm.h"



code_t app_main_exit(proc_t *proc) {
    sys.state = OS_STATE_STOPPING;

    sys.state = OS_STATE_STOPPED;

    return CODE_SUCCESS;
}

void app_wait_for_os_exit() {
    sleep_ms(1000);
}

int app_main(void *args) {    
#ifdef T3_CONFIGURE_ENV
    #include "env.h"
    configure_env();
#endif
    
    code_t result = os_run(app_main_exit);

    if (result != CODE_SUCCESS) {
        error(result, "failed to initialize system");
        return result;
    }

#if CFG_SYS_SYSTICK_ENABLED
    debug("entering main loop");
    // TODO: any way to do a sleep that can be interrupted (on exit)?
    while (sys.state < OS_STATE_STOPPING) {
        app_wait_for_os_exit();
    }
#endif

    debug("main function is exiting");

    return result;
}
