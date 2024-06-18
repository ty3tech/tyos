#include "t3/rp2/core.h"
#include "t3/rp2/io.h"
#include "t3/hal/sys.h"
#include "t3/rp2/proc.h"
#include "t3/rp2/net.h"
#include "t3/hal/proc.h"
#include "pico/runtime.h"
#include "hardware/watchdog.h"
#include "hardware/adc.h"
#include "hardware/exception.h"
#include "hardware/structs/systick.h"
#include "hardware/regs/m0plus.h"

// #define PARAM_ASSERTIONS_ENABLED_IRQ 1
// #define ASYNC_CONTEXT_THREADSAFE_BACKGROUND_DEFAULT_LOW_PRIORITY_IRQ_HANDLER_PRIORITY 0x70

// enum exception_number {
//     NMI_EXCEPTION        = -14,     /* Non Maskable Interrupt */
//     HARDFAULT_EXCEPTION  = -13,     /* HardFault Interrupt */
//     SVCALL_EXCEPTION     =  -5,     /* SV Call Interrupt */
//     PENDSV_EXCEPTION     =  -2,     /* Pend SV Interrupt */
//     SYSTICK_EXCEPTION    =  -1,     /* System Tick Interrupt */
// };

static void __unhandled_exception(enum exception_number ex, char *name) {
    panic("UNHANDLED EXCEPTION TYPE: %i (%s)", ex, name);
}

static void __nmi_exception_handler_t(void) {
    __unhandled_exception(NMI_EXCEPTION, "NMI Exception");
}

static void __hard_fault_exception_handler_t(void) {
    __unhandled_exception(HARDFAULT_EXCEPTION, "Hard Fault Exception");
}

static void __svc_call_exception_handler_t(void) {
    __unhandled_exception(SVCALL_EXCEPTION, "SVC Call Exception");
}

static void __pendsv_exception_handler_t(void) {
    __unhandled_exception(PENDSV_EXCEPTION, "Pend SV Exception");
}

static void __systick_exception_handler_t(void) {
    __unhandled_exception(SYSTICK_EXCEPTION, "System Tick Exception");
}

static enum exception_number __translate_exception_type(sys_exception_t exception) {
    switch (exception) {
        case SYS_EXCEPTION_SVCALL:
            return SVCALL_EXCEPTION;
        case SYS_EXCEPTION_PENDSV:
            return PENDSV_EXCEPTION;
        case SYS_EXCEPTION_SYSTICK:
            return SYSTICK_EXCEPTION;
        case SYS_EXCEPTION_HARDFAULT:
            return HARDFAULT_EXCEPTION;
        case SYS_EXCEPTION_NMI:
            return NMI_EXCEPTION;
        default:
            fatal(CODE_INVALID_OPTION, "invalid sys_exception_t type: %i", exception);
            return 0;
    }
}


code_t hal_sys_init() {
    code_t result = CODE_SUCCESS;

    stdio_init_all();
    adc_init();
    adc_run(false);
    adc_fifo_drain();

    rp2_async_proc_reset();

    if (watchdog_caused_reboot()) {
        debug("rebooted by watchdog!");
    } else {
        debug("clean boot");
    }

    uart_set_translate_crlf(uart0, false);
    uart_set_translate_crlf(uart1, false);

#if OS_CAPS_NET_WIFI || OS_CAPS_NET_BLE
    result = rp2_net_init();
#endif
    
    return result;
}

code_t hal_set_exception_handler(sys_exception_t exception, sys_handler_t handler) {
    if (handler == NULL) {
        return CODE_NULL_REF;
    }
    exception_handler_t ex_handler = (exception_handler_t)handler;
    enum exception_number ex_num = __translate_exception_type(exception);
    exception_set_exclusive_handler(ex_num, ex_handler);
    return CODE_SUCCESS;
}

code_t hal_systick_enable(sys_handler_t systick_handler, sys_handler_t svc_call_handler, sys_handler_t pendsv_handler) {
    hal_set_exception_handler(SYS_EXCEPTION_SYSTICK, systick_handler);
    hal_set_exception_handler(SYS_EXCEPTION_SVCALL, svc_call_handler);
    hal_set_exception_handler(SYS_EXCEPTION_PENDSV, pendsv_handler);

    hw_set_bits(&systick_hw->csr, M0PLUS_SYST_CSR_CLKSOURCE_BITS | M0PLUS_SYST_CSR_ENABLE_BITS | M0PLUS_SYST_CSR_TICKINT_BITS);
    hw_set_bits(&systick_hw->rvr, M0PLUS_SYST_CALIB_TENMS_BITS);

    return CODE_SUCCESS;
}

code_t hal_sys_deinit() {
    // TODO: lots more
    code_t result = CODE_SUCCESS;

#if OS_CAPS_NET_WIFI || OS_CAPS_NET_BLE
    result = rp2_net_deinit();
#endif

    return result;
}