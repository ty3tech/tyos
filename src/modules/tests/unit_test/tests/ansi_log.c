#include "t3/modules/tests/unit_test/module.h"
#include "t3/component.h"
#include "t3/containers/arraylist.h"
#include "t3/core/log.h"
#include "t3/sys/os.h"
#include "t3/rand.h"


typedef struct {
    debug_name();
    len_t passed;
    len_t failed;
    len_t total;
    len_t skipped;
    arraylist_t errors;
    arraylist_t warnings;
} unit_test_t;


static component_log_t __log;

void run_test_ansi_log() {
    int i = 0;
    unit_test_t test = {
        .passed = 0,
        .failed = 0,
        .total = 0,
        .skipped = 0,
    };
    arraylist_init(&test.errors, &ARRAYLIST_CREATE_ARGS_DEF());
    arraylist_init(&test.warnings, &ARRAYLIST_CREATE_ARGS_DEF());

    log_config_t log_config = LOG_CONFIG_CREATE_ARGS_DEF();
    log_config.panic_on_fatal = false;
    log_config.clock = &sys.clk;
    log_config.print_timestamp = true;
    log_config.threshold = LOG_DEBUG;
    component_log_init(&__log, &test, "ansi_log_test", &log_config);

    component_header2(&__log, "SIMPLE SEVERITY TESTS");

    for (i = 0; i < 128; i++) {
        component_debug(&__log, "debug message %d", i);
        component_verbose(&__log, "verbose message %d", i);
        component_info(&__log, "info message %d", i);
        component_warn(&__log, "warning message %d", i);
        component_error(&__log, CODE_TEST_ERROR, "error message %d", i);
        component_fatal(&__log, CODE_TEST_ERROR, "fatal message %d", i);
    }

    blob_t *blob = rand_blob(256, 256, 32, 126);
    component_header2(&__log, "256 BYTE BLOB TESTS");

    for (i = 0; i < 8; i++) {
        component_debug(&__log, "debug message %d", i);
        component_verbose(&__log, "verbose message %d", i);
        component_info(&__log, "info message %d", i);
        component_warn(&__log, "warning message %d", i);
        component_error(&__log, CODE_TEST_ERROR, "error message %d", i);
        component_fatal(&__log, CODE_TEST_ERROR, "fatal message %d", i);

    }

    blob_dispose(blob);

    blob = rand_blob(640, 640, 32, 126);
    component_header2(&__log, "640 BYTE BLOB TESTS");

    for (i = 0; i < 2; i++) {
        component_debug(&__log, "debug message %d", i);
        component_verbose(&__log, "verbose message %d", i);
        component_info(&__log, "info message %d", i);
        component_warn(&__log, "warning message %d", i);
        component_error(&__log, CODE_TEST_ERROR, "error message %d", i);
        component_fatal(&__log, CODE_TEST_ERROR, "fatal message %d", i);
    }

    blob_dispose(blob);
}