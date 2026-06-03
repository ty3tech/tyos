#pragma once

#include "t3_common.h"
#include "t3/hal/cpu.h"


typedef enum {
    SYS_EXCEPTION_HARDFAULT,
    SYS_EXCEPTION_NMI,
    SYS_EXCEPTION_SVCALL,
    SYS_EXCEPTION_PENDSV,
    SYS_EXCEPTION_SYSTICK,
    SYS_EXCEPTION_MAX
} sys_exception_t;

typedef void(*sys_handler_t)(void);

extern code_t hal_sys_translate_native_code(int native_code);
extern int hal_sys_translate_os_code(code_t os_code);
extern code_t hal_sys_init();
extern code_t hal_sys_update(inst_num_t core_num);
extern code_t hal_set_exception_handler(sys_exception_t exception, sys_handler_t handler);
extern code_t hal_sys_tick_register(sys_handler_t systick_handler, ticks_t interval);
extern code_t hal_sys_idle_register(sys_handler_t sys_handler);
extern void hal_sys_panic(code_t code, const char *msg, ...);
extern void hal_sys_panicv(code_t code, const char *msg, va_list valist);
extern code_t hal_sys_deinit();
extern void hal_sys_debug_break();