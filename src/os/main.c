#include "t3_common.h"
#include "t3/sys/kernel.h"


#if OS_CAPS(SYS_MAIN)


WEAK void wait_for_os_exit() {
#if OS_CAPS(CORE_TIME)
#include "t3/core/time.h"
    nop();
    // sleep_ms(1000);
#endif
}

int CFG_SYS_ENTRY_POINT_NAME(void *args) {    
#ifdef T3_CONFIGURE_ENV
    #include "env.h"

    configure_env();
#endif
    
#if OS_CAPS(SYS_MAIN)
    code_t result = os_run();
#else
    #error "SYS_MAIN is not enabled, main function will exit"
#endif

    if (result != CODE_SUCCESS) {
#if OS_CAPS(CORE_LOG)
#include "t3/core/log.h"
        error(result, "failed to initialize system");
#endif
        return result;
    }

#if CFG_SYS_SYSTICK_ENABLED
    // TODO: any way to do a sleep that can be interrupted (on exit)?
    while (sys.state < OS_STATE_STOPPING) {
        wait_for_os_exit(); 
    }
#endif

    return result;
}

#endif