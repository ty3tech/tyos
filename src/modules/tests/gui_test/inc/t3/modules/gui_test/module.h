#pragma once

#include "ids.h"
#include "t3/core/log.h"
#include "t3/sys/kernel.h"
#include "t3/sys/modules.h"
#include "t3/sys/kernel.h"
#include "t3/sys/messages.h"
#include "t3/io/uart.h"

typedef struct {
    module_t base;
} gui_test_module_t;


extern gui_test_module_t mod;


code_t gui_test_init();
code_t gui_test_get_streams(stream_t **send, stream_t **recv);
code_t gui_test_start();
code_t gui_test_update();
code_t gui_test_stop();
