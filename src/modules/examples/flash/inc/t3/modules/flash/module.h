#pragma once

#include "t3/modules/examples/flash/t3_config.h"
#include "t3/core.h"
#include "ids.h"
#include "t3/core/log.h"
#include "t3/sys/kernel.h"
#include "t3/sys/modules.h"
#include "t3/sys/messages.h"

typedef struct {
    module_t base;
} flash_example_module_t;


extern flash_example_module_t flash_example_mod;


code_t flash_example_init();
code_t flash_example_get_streams(stream_t **send, stream_t **recv);
code_t flash_example_start();
code_t flash_example_update();
code_t flash_example_stop();
code_t flash_example_dispose();
