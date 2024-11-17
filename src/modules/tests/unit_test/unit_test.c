#include "t3/modules/tests/unit_test/module.h"
#include "t3/time.h"
#include "t3/sys/os.h"


static int __unit_tests_running = 0;
static ticks_t __msg_elapsed = 0;

static void __unit_tests_finished();


static void __run_unit_tests() {
    info("starting unit tests...");
    
#if UNIT_TEST_ANSI_LOG
    __unit_tests_running++;
    run_test_ansi_log();
#endif

    __unit_tests_finished();
}

static void __restart_unit_tests(void *args) {
    __unit_tests_running = 0;
    __run_unit_tests();
}

static void __unit_tests_finished() {
    info("unit tests finished.");
    info("restarting unit tests in %u seconds...", UNIT_TEST_RESTART_SEC);
    os_reg_timed_func(time_convert(UNIT_TEST_RESTART_SEC, TIME_PREC_S, TIME_PREC_TICKS), 0, __restart_unit_tests, NULL);
}

static void __init_comm() {
}

code_t unit_test_init() {
    __init_comm();
    return CODE_SUCCESS;
}

code_t unit_test_get_streams(stream_t **send, stream_t **recv) {
    *send = NULL;
    *recv = NULL;

    return CODE_UNIMPLEMENTED;
}

code_t unit_test_start() {
    __run_unit_tests();
    
    return CODE_SUCCESS;
}

code_t unit_test_update() {
    if (__unit_tests_running > 0) {
        if (time_convert(__msg_elapsed, TIME_PREC_TICKS, TIME_PREC_MS) >= UNIT_TEST_MSG_INTERVAL_MS) {
            __msg_elapsed -= UNIT_TEST_MSG_INTERVAL_MS;
            info("%d unit tests running...", __unit_tests_running);
        } else {
            __msg_elapsed += sys.clk.elapsed;
        }
    }

    return CODE_SUCCESS;
}

code_t unit_test_stop() {
    return CODE_SUCCESS;
}