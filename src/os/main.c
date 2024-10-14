#include "ids.h"
#include "t3_common.h"
#include "t3/hal/core.h"
#include "t3/io/board.h"
#include "t3/time.h"
#include "t3/io/pins.h"
#include "t3/log.h"
#include "t3/sys/modules.h"
#include "t3/sys/os.h"
#include "t3/sys/comm.h"



code_t main_exit(proc_t *proc) {
    sys.state = OS_STATE_STOPPING;

    sys.state = OS_STATE_STOPPED;

    return CODE_SUCCESS;
}

volatile void wait_for_os_exit() {
    sleep_ms(1000);
}

int CFG_PORT_ENTRY_POINT_NAME(void *args) {    
#ifdef T3_CONFIGURE_ENV
    #include "env.h"
    configure_env();
#endif
    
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
