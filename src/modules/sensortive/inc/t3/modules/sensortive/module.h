#pragma once

#include "ids.h"
#include "t3/core/log.h"
#include "t3/sys/kernel.h"
#include "t3/sys/modules.h"
#include "t3/sys/kernel.h"
#include "t3/sys/messages.h"
#include "t3/io/uart.h"
#include "t3/io/sensors.h"


typedef struct {
    module_t base;
    uart_t *uart_comm;
    sensor_t motion_sensor;
} sensortive_module_t;


extern sensortive_module_t mod;


code_t sensortive_init();
code_t sensortive_get_streams(stream_t **send, stream_t **recv);
code_t sensortive_start();
code_t sensortive_update();
code_t sensortive_stop();
