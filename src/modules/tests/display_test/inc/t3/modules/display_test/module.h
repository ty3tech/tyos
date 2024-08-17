#pragma once

#include "ids.h"
#include "t3/log.h"
#include "t3/sys/os.h"
#include "t3/sys/modules.h"
#include "t3/sys/os.h"
#include "t3/sys/messages.h"
#include "t3/io/uart.h"

typedef struct {
    module_t base;
} display_test_module_t;


extern display_test_module_t mod;


code_t display_test_init();
code_t display_test_get_streams(stream_t **send, stream_t **recv);
code_t display_test_start();
code_t display_test_update();
code_t display_test_stop();
