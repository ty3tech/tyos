#include "t3/rp2/core.h"
#include "t3/rp2/io.h"
#include "t3/hal/sys.h"
#include "t3/rp2/proc.h"
#include "t3/rp2/adc.h"
#include "t3/rp2/net.h"
#include "t3/rp2/cpu.h"
#include "t3/hal/cpu.h"
#include "pico/runtime.h"
#include "hardware/watchdog.h"
#include "hardware/exception.h"
#include "hardware/structs/systick.h"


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

int hal_sys_translate_os_code(code_t os_code) {
    // TODO: fill in the rest of these error code translations
    switch (os_code) {
        case CODE_SUCCESS:
            return PICO_OK;
        default:
            return PICO_ERROR_GENERIC;
    }
}


    // enum pico_error_codes {
    //     PICO_OK = 0,                                ///< No error; the operation succeeded
    //     PICO_ERROR_NONE = 0,                        ///< No error; the operation succeeded
    //     PICO_ERROR_GENERIC = -1,                    ///< An unspecified error occurred
    //     PICO_ERROR_TIMEOUT = -2,                    ///< The function failed due to timeout
    //     PICO_ERROR_NO_DATA = -3,                    ///< Attempt for example to read from an empty buffer/FIFO
    //     PICO_ERROR_NOT_PERMITTED = -4,              ///< Permission violation e.g. write to read-only flash partition, or security violation
    //     PICO_ERROR_INVALID_ARG = -5,                ///< Argument is outside of range of supported values`
    //     PICO_ERROR_IO = -6,                         ///< An I/O error occurred
    //     PICO_ERROR_BADAUTH = -7,                    ///< The authorization failed due to bad credentials
    //     PICO_ERROR_CONNECT_FAILED = -8,             ///< The connection failed
    //     PICO_ERROR_INSUFFICIENT_RESOURCES = -9,     ///< Dynamic allocation of resources failed
    //     PICO_ERROR_INVALID_ADDRESS = -10,           ///< Address argument was out-of-bounds or was determined to be an address that the caller may not access
    //     PICO_ERROR_BAD_ALIGNMENT = -11,             ///< Address was mis-aligned (usually not on word boundary)
    //     PICO_ERROR_INVALID_STATE = -12,             ///< Something happened or failed to happen in the past, and consequently we (currently) can't service the request
    //     PICO_ERROR_BUFFER_TOO_SMALL = -13,          ///< A user-allocated buffer was too small to hold the result or working state of this function
    //     PICO_ERROR_PRECONDITION_NOT_MET = -14,      ///< The call failed because another function must be called first
    //     PICO_ERROR_MODIFIED_DATA = -15,             ///< Cached data was determined to be inconsistent with the actual version of the data
    //     PICO_ERROR_INVALID_DATA = -16,              ///< A data structure failed to validate
    //     PICO_ERROR_NOT_FOUND = -17,                 ///< Attempted to access something that does not exist; or, a search failed
    //     PICO_ERROR_UNSUPPORTED_MODIFICATION = -18,  ///< Write is impossible based on previous writes; e.g. attempted to clear an OTP bit
    //     PICO_ERROR_LOCK_REQUIRED = -19,             ///< A required lock is not owned
    //     PICO_ERROR_VERSION_MISMATCH = -20,          ///< A version mismatch occurred (e.g. trying to run PIO version 1 code on RP2040)
    //     PICO_ERROR_RESOURCE_IN_USE = -21            ///< The call could not proceed because requires resourcesw were unavailable
    // };
code_t hal_sys_translate_native_code(int native_code) {
    // TODO: fill in the rest of these error code translations
    switch (native_code) {
        case PICO_OK:
            return CODE_SUCCESS;
        case PICO_ERROR_TIMEOUT:
            return CODE_TIMEOUT;
        case PICO_ERROR_INVALID_ARG:
            return CODE_INVALID_ARGS;
        case PICO_ERROR_INVALID_STATE:
            return CODE_INVALID_STATE;
        default:
            return CODE_ERROR;
    }
}

#if OS_CAPS(SYS_SYSTICK)
static pool_t __systick_alarm_pool;

static int64_t __systick_alarm_callback(async_alarm_t *alarm) {
    if (alarm == NULL) {
        error(CODE_NULL_REF, "__systick_alarm_callback: alarm is NULL");
        return 0;
    }
    if (alarm->state == NULL) {
        error(CODE_NULL_REF, "__systick_alarm_callback: alarm state is NULL");
        return 0;
    }
    sys_handler_t handler = (sys_handler_t)alarm->state;
    if (handler == NULL) {
        error(CODE_NULL_REF, "__systick_alarm_callback: handler is NULL");
        return 0;
    }
    handler();
    return alarm->frequency;
}

WEAK code_t hal_sys_tick_register(sys_handler_t systick_handler, ticks_t interval) {
    // basic implementation using alarms
    if (systick_handler == NULL) {
        return CODE_NULL_REF;
    }

    async_alarm_t *alarm = pool_take(&__systick_alarm_pool);
    if (alarm == NULL) {
        return error(CODE_NULL_REF, "hal_sys_tick_register: failed to take alarm from pool");
    }

    async_alarm_init(alarm, __systick_alarm_callback, systick_handler);
    alarm->frequency = interval;
    alarm->state = (void *)systick_handler;
    alarm->callback = __systick_alarm_callback;
    if_not_try(async_alarm_start_rel(alarm, interval)) {
        return error(_os_code, "hal_sys_tick_register: failed to start alarm for handler %p with interval %u", systick_handler, interval);
    } 

    return CODE_SUCCESS;

    // hal_set_exception_handler(SYS_EXCEPTION_SYSTICK, systick_handler);
    // return CODE_SUCCESS;
}

WEAK code_t hal_sys_tick_unregister(sys_handler_t systick_handler) {
    iterator_t itr;
    try_fail(container_get_iterator(&__systick_alarm_pool.base, &itr, ITERATOR_TARGET_ITEM_VALUE, ITERATOR_ITEM_TYPE_ACTIVE, ITERATOR_DIR_FORWARD));
    while (iterator_next(&itr)) {
        async_alarm_t *alarm = (async_alarm_t *)itr.current;
        if (alarm->state == (void *)systick_handler) {
            async_alarm_cancel(alarm);
            pool_return(&__systick_alarm_pool, alarm);
            return CODE_SUCCESS;
        }
    }
    return error(CODE_NOT_FOUND, "hal_sys_tick_unregister: failed to find alarm for handler %p", systick_handler);
}
#endif

code_t hal_sys_init() {
    code_t result = CODE_SUCCESS;

    stdio_init_all();

#if HAL_CAPS(ADC)
    rp2_adc_init();
#endif

    if (watchdog_caused_reboot()) {
        debug("rebooted by watchdog!");
    } else {
        debug("clean boot");
    }

#if OS_CAPS(SYS_SYSTICK)
    pool_config_t alarm_pool_config = POOL_CONFIG(
        .item_type = { .datatype = DATATYPE_OBJECT, .size_hint = sizeof(async_alarm_t) },
        .auto_expand = true,
        .init_capacity = 4, // TODO: make this configurable
    );
    pool_init(&__systick_alarm_pool, &alarm_pool_config);
#endif
    
#if CAPS(NET, WIFI)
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


#define weak_raw_vprintf vprintf

void __attribute__((noreturn)) hal_sys_panicv(code_t code, const char_t *msg, va_list valist) {
    puts("\n*** PANIC ***\n");
    if (msg) {
#if LIB_PICO_PRINTF_NONE
        puts(msg);
#else
#if PICO_PRINTF_ALWAYS_INCLUDED
        vprintf(msg, valist);
#else
        weak_raw_vprintf(msg, valist);
#endif
        puts("\n");
#endif
    }

    exit(1);
}

code_t hal_sys_deinit() {
    // TODO: lots more
    code_t result = CODE_SUCCESS;

#if CAPS(NET, WIFI)
    result = rp2_net_deinit();
#endif


    return result;
}