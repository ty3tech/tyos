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
#include <signal.h>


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

code_t hal_sys_tick_register(sys_handler_t systick_handler, ticks_t interval) {
    // hal_set_exception_handler(SYS_EXCEPTION_SVCALL, svc_call_handler);
    // hal_set_exception_handler(SYS_EXCEPTION_PENDSV, isr_pendsv);
#if __RP2040__

    time_base_t interval_ms = time_convert(interval, TIME_PREC_TICKS, TIME_PREC_MS);
    if (interval_ms < 1) {
        error(CODE_INVALID_ARGS, "systick interval too low, must be at least 1ms");
        interval_ms = 1;
    }
    if (interval_ms > 1000) {
        error(CODE_INVALID_ARGS, "systick interval too high, must be at most 1000ms");
        interval_ms = 1000;
    }

    uint32_t rvr_value = (uint32_t)(interval_ms * 125000) - 1;
    if (rvr_value > 0x00FFFFFF) {
        error(CODE_INVALID_ARGS, "systick interval too high, rvr value %lu exceeds max of 0x00FFFFFF", rvr_value);
        rvr_value = 0x00FFFFFF;
    }

    systick_hw->csr = 0; 	    //Disable 
	systick_hw->rvr = rvr_value; //Standard System clock (125Mhz)/ (rvr value + 1) = 1ms 
	systick_hw->cvr = 0;        //clear the count to force initial reload
    systick_hw->csr = 0x7;      //Enable Systic, Enable Exceptions	

    // systick_hw->csr = 0x5;
    // systick_hw->rvr = 0x00FFFFFF; // TODO: calculate interval value
    // hw_set_bits(&systick_hw->csr, 0x5);
    // hw_set_bits(&systick_hw->rvr, M0PLUS_SYST_CALIB_TENMS_BITS);
    // hw_set_bits(&systick_hw->csr, M0PLUS_SYST_CSR_CLKSOURCE_BITS | M0PLUS_SYST_CSR_ENABLE_BITS | M0PLUS_SYST_CSR_TICKINT_BITS);
    // TODO: calculate interval value
    // hw_set_bits(&systick_hw->rvr, M0PLUS_SYST_CALIB_TENMS_BITS);
#elif __RP2350__
    hw_set_bits(&systick_hw->csr, M33_SYST_CSR_CLKSOURCE_BITS | M33_SYST_CSR_ENABLE_BITS | M33_SYST_CSR_TICKINT_BITS);
    // TODO: calculate interval value
    hw_set_bits(&systick_hw->rvr, M33_SYST_CALIB_TENMS_BITS);
#else
#error "unable to determine RP2 chipset"
#endif
    hal_set_exception_handler(SYS_EXCEPTION_SYSTICK, systick_handler);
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