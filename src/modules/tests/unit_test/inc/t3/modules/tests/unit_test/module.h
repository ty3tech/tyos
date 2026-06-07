#pragma once

// #include "t3/modules/tests/unit_test/config.h"
#include "t3/modules/tests/unit_test/t3_config.h"
#include "t3/core.h"
#include "ids.h"
#include "t3/core/log.h"
#include "t3/sys/kernel.h"
#include "t3/sys/modules.h"
#include "t3/sys/messages.h"
#include "t3/coroutines.h"
#include "t3/containers/arraylist.h"
#include "t3/core/mem.h"
#include "t3/rand.h"


#define UNIT_TEST_RESTART_SEC 3
#define UNIT_TEST_MSG_INTERVAL_MS 1000


#define UNIT_TEST_ANSI_LOG 0
#define UNIT_TEST_LINKLIST 1



typedef struct {
    debug_name()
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


typedef unit_test_t *(*unit_test_runner_t)(cr_t *cr);

code_t unit_test_init();
code_t unit_test_get_streams(stream_t **send, stream_t **recv);
code_t unit_test_start();
code_t unit_test_update();
code_t unit_test_stop();


unit_test_t *run_test_ansi_log(cr_t *cr);
unit_test_t *run_test_linklist(cr_t *cr);
