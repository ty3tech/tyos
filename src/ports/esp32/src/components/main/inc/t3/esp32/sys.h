#pragma once




#include "t3/hal/sys.h"



void initialize_hal_logging();
code_t hal_sys_translate_native_code(int native_code);
int hal_sys_translate_os_code(code_t os_code);
