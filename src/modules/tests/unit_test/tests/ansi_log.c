#include "t3/modules/tests/unit_test/module.h"
#include "t3/component.h"
#include "t3/core/log.h"
#include "t3/sys/os.h"
#include "t3/rand.h"





static component_log_t __log;

static void __run_blob_test(unit_test_t *test, len_t blob_size) {
    component_header2(&__log, "%u BYTE BLOB TESTS", blob_size);
    blob_t *blob = NULL;
    for (int i = 0; i < 8; i++) {
        blob = rand_blob(blob_size, blob_size, 48, 122);
        for (int s = 0; s < LOG_NONE; s++) {
            component_log_write(&__log, s, CODE_SUCCESS, blob->buf, valist_empty);
            test->total++;
        }
        blob_dispose(blob);
    }
}

unit_test_t *run_test_ansi_log(cr_t *cr) {
    int i = 0;
    cr_context(unit_test_t, test);

    len_t mem_start = mem->stats.total.available;
    cr_begin();

    arraylist_init(&test->errors, &ARRAYLIST_CREATE_ARGS_DEF());
    arraylist_init(&test->warnings, &ARRAYLIST_CREATE_ARGS_DEF());

    log_config_t log_config = LOG_CONFIG_CREATE_ARGS_DEF();
    log_config.panic_on_fatal = false;
    log_config.clock = &sys.clk;
    log_config.print_timestamp = true;
    log_config.threshold = LOG_DEBUG;
    component_log_init(&__log, &test, "ansi_log_test", &log_config);

    mem_start = mem->stats.total.available;

    component_header2(&__log, "SIMPLE SEVERITY TESTS");

    for (i = 0; i < 128; i++) {
        component_debug(&__log, "debug message %d", i);
        component_verbose(&__log, "verbose message %d", i);
        component_info(&__log, "info message %d", i);
        component_warn(&__log, "warning message %d", i);
        component_error(&__log, CODE_TEST_ERROR, "error message %d", i);
        component_fatal(&__log, CODE_TEST_ERROR, "fatal message %d", i);
        test->total += 6;
    }
    if (mem->stats.total.available != mem_start) {
        error(CODE_TEST_ERROR, "memory leak detected: %u bytes", mem_start - mem->stats.total.available);
    }
    cr_yieldx(test);
    
    __run_blob_test(test, 256);
    if (mem->stats.total.available != mem_start) {
        error(CODE_TEST_ERROR, "memory leak detected: %u bytes", mem_start - mem->stats.total.available);
    }
    cr_yieldx(test);

    __run_blob_test(test, 640);
    if (mem->stats.total.available != mem_start) {
        error(CODE_TEST_ERROR, "memory leak detected: %u bytes", mem_start - mem->stats.total.available);
    }
    cr_yieldx(test);

    __run_blob_test(test, 1024);
    if (mem->stats.total.available != mem_start) {
        error(CODE_TEST_ERROR, "memory leak detected: %u bytes", mem_start - mem->stats.total.available);
    }
    cr_endx(CODE_SUCCESS, test);

    ansi_log_t ansi;
    ansi_log_init(&ansi, &def_log);

    ansi_log_style_begin(&ansi, "bold", "red", "black");
    // ansi_log_style_text

}


void __run_test_ansi_log() {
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

    blob_t *blob = NULL;
    __run_blob_test(&test, 256);
    __run_blob_test(&test, 640);
    __run_blob_test(&test, 1024);
}