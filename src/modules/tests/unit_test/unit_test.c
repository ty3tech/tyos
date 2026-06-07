#include "t3/modules/tests/unit_test/module.h"
#include "t3/time.h"
#include "t3/sys/kernel.h"


static int __unit_tests_running = -1;
static id32_t __unit_test_restart_id = 0;
static ticks_t __msg_elapsed = 0;
static cr_t __cr_unit_tests = {0};
static cr_t __cr_test_ansi_log = {0};
static cr_t __cr_test_linklist = {0};


// #define RUN_UNIT_TEST(_cr, _runner, _name) \
//     { \
//         __unit_tests_running++; \
//         unit_test_t *test = NULL; \
//         while (!cr_is_finished(_cr)) { \
//             test = _runner(_cr); \
//             if (cr_is_finished(_cr)) { \
//                 break; \
//             } \
//             cr_yield(); \
//         } \
//         if (test != NULL) { \
//             info("%s tests finished. %d total tests run.", _name, test->total); \
//         } else { \
//             error(CODE_NULL_REF, "%s test failed to run", _name); \
//         } \
//         __unit_tests_running--; \
//         cr_yield(); \
//     }

// static void __run_unit_test(cr_t *cr, unit_test_runner_t runner, const char *test_name) {
//     __unit_tests_running++;
//     unit_test_t *test = NULL;
//     while (!cr_is_finished(&__cr_unit_tests)) {
//         test = runner(&__cr_unit_tests);

//         if (cr_is_finished(&__cr_unit_tests)) {
//             break;
//         }
//         cr_yield();
//     }
//     if (test != NULL) {
//         info("%s tests finished. %d total tests run.", test_name, test->total);
//     } else {
//         error(CODE_NULL_REF, "%s test failed to run", test_name);
//     }
//     __unit_tests_running--;
//     cr_yield();
// }

static code_t __run_unit_tests(cr_t *cr) {
    cr_begin();

    info("starting unit tests...");
    unit_test_t *test = NULL;
    
#if UNIT_TEST_ANSI_LOG
    __unit_tests_running++;
    while (!cr_is_finished(&__cr_test_ansi_log)) {
        test = run_test_ansi_log(&__cr_test_ansi_log);

        if (cr_is_finished(&__cr_test_ansi_log)) {
            break;
        }
        cr_yield();
    }
    if (test != NULL) {
        info("ansi log tests finished. %d total tests run.", test->total);
    } else {
        error(CODE_NULL_REF, "ansi log test failed to run");
    }
    __unit_tests_running--;
    cr_yield();
#endif

#if UNIT_TEST_LINKLIST
    __unit_tests_running++;
    while (!cr_is_finished(&__cr_test_linklist)) {
        test = run_test_linklist(&__cr_test_linklist);

        if (cr_is_finished(&__cr_test_linklist)) {
            break;
        }
        cr_yield();
    }
    if (test != NULL) {
        info("linklist tests finished. %d total tests run.", test->total);
    } else {
        error(CODE_NULL_REF, "linklist test failed to run");
    }
    __unit_tests_running--;
    cr_yield();
#endif

    cr_end();
}

static void __restart_unit_tests(timed_func_t *timer) {
    __unit_tests_running = 0;
    cr_init(&__cr_unit_tests);
    cr_init(&__cr_test_ansi_log);
    cr_init(&__cr_test_linklist);
    
    __run_unit_tests(&__cr_unit_tests);
}

static void __unit_tests_finished() {
    info("unit tests finished.");
    info("restarting unit tests in %u seconds...", UNIT_TEST_RESTART_SEC);
    // os_reg_timed_func(time_convert(UNIT_TEST_RESTART_SEC, TIME_PREC_S, TIME_PREC_TICKS), 0, __restart_unit_tests, NULL);
    os_reg_func_delay(__unit_test_restart_id, time_convert(UNIT_TEST_RESTART_SEC, TIME_PREC_S, TIME_PREC_TICKS), 0, PRIORITY_DEFAULT, __restart_unit_tests, NULL);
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
    return CODE_SUCCESS;
}

code_t unit_test_update() {
    if (__unit_tests_running < 0) {
        // unit tests not started yet, run immediately
        __unit_tests_running = 0;
        __restart_unit_tests(NULL);
    } else if (!cr_is_finished(&__cr_unit_tests)) {
        info("%d unit tests running...", __unit_tests_running);
        __run_unit_tests(&__cr_unit_tests);

        // if (time_convert(__msg_elapsed, TIME_PREC_TICKS, TIME_PREC_MS) >= UNIT_TEST_MSG_INTERVAL_MS) {
        //     __msg_elapsed -= UNIT_TEST_MSG_INTERVAL_MS;
        // } else {
        //     __msg_elapsed += sys.clk.elapsed;
        // }
    }

    return CODE_SUCCESS;
}

code_t unit_test_stop() {
    return CODE_SUCCESS;
}

