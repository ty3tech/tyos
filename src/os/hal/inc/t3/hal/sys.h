#pragma once


#include HAL_SYS_INCLUDE


typedef enum {
    SYS_EXCEPTION_HARDFAULT,
    SYS_EXCEPTION_NMI,
    SYS_EXCEPTION_SVCALL,
    SYS_EXCEPTION_PENDSV,
    SYS_EXCEPTION_SYSTICK,
    SYS_EXCEPTION_MAX
} sys_exception_t;

typedef void(*sys_handler_t)(void);

extern code_t hal_sys_init();
extern code_t hal_set_exception_handler(sys_exception_t exception, sys_handler_t handler);
extern code_t hal_systick_enable(sys_handler_t systick_handler, sys_handler_t svc_call_handler, sys_handler_t pendsv_handler);
extern code_t hal_sys_deinit();
