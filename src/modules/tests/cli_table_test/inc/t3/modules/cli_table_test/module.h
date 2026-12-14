#pragma once

#include "t3/core.h"
#include "ids.h"
#include "t3/core/log.h"
#include "t3/cli.h"
#include "t3/sys/kernel.h"
#include "t3/sys/modules.h"
#include "t3/sys/messages.h"


typedef struct {
    module_t base;
} cli_table_test_module_t;


extern cli_table_test_module_t cli_table_test_mod;


code_t cli_table_test_init();
code_t cli_table_test_get_streams(stream_t **send, stream_t **recv);
code_t cli_table_test_start();
code_t cli_table_test_enable(bool enabled);
code_t cli_table_test_update();
code_t cli_table_test_stop();
code_t cli_table_test_dispose();
