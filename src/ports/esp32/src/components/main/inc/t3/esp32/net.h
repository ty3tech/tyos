#pragma once 


#include "t3/esp32/core.h"

#if OS_CAPS(NET_WIFI_CLIENT)

code_t t3_esp32_init_networking();
code_t t3_esp32_dispose_networking();

#endif

