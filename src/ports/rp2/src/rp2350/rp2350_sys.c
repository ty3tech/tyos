#include "t3_common.h"
#include "t3/hal/sys.h"
#include "t3/time.h"
#include "hardware/structs/systick.h"


#if __RP2350__

// TODO: implement lower level systick?

// code_t hal_sys_tick_register(sys_handler_t systick_handler, ticks_t interval) {
//     // hal_set_exception_handler(SYS_EXCEPTION_SVCALL, svc_call_handler);
//     // hal_set_exception_handler(SYS_EXCEPTION_PENDSV, isr_pendsv);

//     hal_set_exception_handler(SYS_EXCEPTION_SYSTICK, systick_handler);
//     return CODE_SUCCESS;
// }


#else
#error "rp2350_sys.c is only for RP2350 chipset"
#endif