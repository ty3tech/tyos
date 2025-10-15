#include "t3/sys/context.h"
#include "t3/sys/proc.h"


code_t context_store() {
#if OS_CAPS(SYS_THREAD)

#endif

#if OS_CAPS(SYS_PROC)
    if (PROC_CURRENT != NULL) {
        // Store the current context
    }
#endif
    return CODE_UNHANDLED;
}

code_t context_resume() {
#if OS_CAPS(SYS_THREAD)

#endif

#if OS_CAPS(SYS_PROC)
    if (PROC_CURRENT != NULL) {
        // Store the current context
    }
#endif
    return CODE_UNHANDLED;
}
