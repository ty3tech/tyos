#pragma once

// #include "t3/modules/tests/unit_test/config.h"
#include "t3/core.h"
#include "ids.h"
#include "t3/core/log.h"
#include "t3/sys/os.h"
#include "t3/sys/modules.h"
#include "t3/sys/messages.h"
#include "t3/coroutines.h"
#include "t3/containers/arraylist.h"


typedef struct {
    debug_name();
    len_t passed;
    len_t failed;
    len_t total;
    len_t skipped;
    arraylist_t errors;
    arraylist_t warnings;
} unit_test_t;


typedef struct {
    module_t base;
} unit_test_module_t;


extern unit_test_module_t unit_test_mod;


code_t unit_test_init();
code_t unit_test_get_streams(stream_t **send, stream_t **recv);
code_t unit_test_start();
code_t unit_test_update();
code_t unit_test_stop();


unit_test_t *run_test_ansi_log(cr_t *cr);