#include "t3/modules/tests/unit_test/module.h"


static int __unit_tests_running = 0;


static void __run_unit_tests() {
    info("starting unit tests...");
    
#if UNIT_TEST_ANSI_LOG
    run_test_ansi_log();
#endif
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
        debug("%d unit tests running...", __unit_tests_running);
    }

    return CODE_SUCCESS;
}

code_t unit_test_stop() {
    return CODE_SUCCESS;
}