#pragma once

#include "ids.h"
#include "t3/log.h"
#include "t3/sys/os.h"
#include "t3/sys/modules.h"
#include "t3/sys/os.h"
#include "t3/sys/messages.h"
#include "t3/io/uart.h"
#include "t3/io/sensors.h"


typedef struct {
    module_t base;
    uart_t *uart_comm;
    sensor_t motion_sensor;
} wifi_module_t;


extern wifi_module_t wifi_module;


code_t wifi_init();
code_t wifi_get_streams(stream_t **send, stream_t **recv);
code_t wifi_start();
code_t wifi_update();
code_t wifi_stop();
