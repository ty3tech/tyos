#pragma once

#include "t3_common.h"
#include "ids.h"
#include "t3/core/log.h"
#include "t3/sys/kernel.h"
#include "t3/sys/modules.h"
#include "t3/sys/kernel.h"
#include "t3/sys/messages.h"
#include "t3/io/uart.h"

typedef struct {
    module_t base;
    uart_t *uart_comm;
} rf_test_module_t;


extern rf_test_module_t mod;


code_t rf_test_init();
code_t rf_test_get_streams(stream_t **send, stream_t **recv);
code_t rf_test_start();
code_t rf_test_update();
code_t rf_test_stop();
