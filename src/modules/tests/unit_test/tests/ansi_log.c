#include "t3/modules/tests/unit_test/module.h"

static log_writer_t __log;

void run_test_ansi_log() {
    log_writer_create_args_t args = LOG_WRITER_CREATE_ARGS_DEF();
    args.panic_on_fatal = false;
    log_writer_init(&__log, &args);

    log_debug(&__log, "debug message 1");
    log_info(&__log, "info message 1");
    log_warn(&__log, "warning message 1");
    log_error(&__log, CODE_TEST_ERROR, "error message 1");
    log_fatal(&__log, CODE_TEST_ERROR, "fatal message 1");
}