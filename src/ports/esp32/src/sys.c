#include "t3/esp32/sys.h"



code_t hal_sys_init();

code_t hal_set_exception_handler(sys_exception_t exception, sys_handler_t handler);

code_t hal_systick_enable(sys_handler_t systick_handler, ticks_t interval);

code_t hal_sys_deinit();

void hal_panic(const char *msg, ...);
