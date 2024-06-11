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


code_t hal_sys_init() {
    code_t result = CODE_SUCCESS;

    exception_set_exclusive_handler(NMI_EXCEPTION, __nmi_exception_handler_t);
    exception_set_exclusive_handler(HARDFAULT_EXCEPTION, __hard_fault_exception_handler_t);
    exception_set_exclusive_handler(SVCALL_EXCEPTION, __svc_call_exception_handler_t);
    exception_set_exclusive_handler(PENDSV_EXCEPTION, __pendsv_exception_handler_t);
    exception_set_exclusive_handler(SYSTICK_EXCEPTION, __systick_exception_handler_t);

    stdio_init_all();
    adc_init();
    adc_run(false);
    adc_fifo_drain();

    rp2_async_proc_reset();

    if (watchdog_caused_reboot()) {
        printf("Rebooted by Watchdog!\n");
    } else {
        printf("Clean boot\n");
    }

    uart_set_translate_crlf(uart0, false);
    uart_set_translate_crlf(uart1, false);

#if OS_CAPS_NET_WIFI || OS_CAPS_NET_BLE
    result = rp2_net_init();
#endif
    
    return result;
}

code_t hal_sys_deinit() {
    code_t result = CODE_SUCCESS;

#if OS_CAPS_NET_WIFI || OS_CAPS_NET_BLE
    result = rp2_net_deinit();
#endif

    return result;
}