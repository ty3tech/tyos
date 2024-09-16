#pragma once

#include "ids.h"
#include "t3/core.h"
#include "t3/log.h"
#include "t3/sys/os.h"
#include "t3/sys/modules.h"
#include "t3/sys/os.h"
#include "t3/sys/messages.h"

typedef struct {
    module_t base;
} snx4165_test_module_t;


extern snx4165_test_module_t mod;


code_t snx4165_test_init();
code_t snx4165_test_get_streams(stream_t **send, stream_t **recv);
code_t snx4165_test_start();
code_t snx4165_test_update();
code_t snx4165_test_stop();
