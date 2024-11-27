#include "t3/modules/tests/unit_test/module.h"
#include "t3/component.h"
#include "t3/cli.h"
#include "t3/core/log.h"
#include "t3/sys/os.h"
#include "t3/rand.h"


#define MIN_CHAR 97
#define MAX_CHAR 122

static char __log_buffer[512];
blob_t __log_blob;
static stream_t __log_stream;
static component_log_t __log;
// static cli_writer_t __cli;

static void __run_blob_test(unit_test_t *test, len_t blob_size) {
    component_header2(&__log, "%u BYTE BLOB TESTS", blob_size);
    blob_t *blob = NULL;
    for (int i = 0; i < 8; i++) {
        blob = rand_blob(blob_size, blob_size, MIN_CHAR, MAX_CHAR, true);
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

    blob_init(&__log_blob, __log_buffer, sizeof(__log_buffer), false);
    bin_stream_init_blob(&__log_stream, &__log_blob, NULL, DATABOUNDS_ERROR);
    // cli_writer_init(&__cli, &__log_stream, &CLI_WRITER_INIT_ARGS());

    arraylist_init(&test->errors, &ARRAYLIST_CREATE_ARGS_DEF());
    arraylist_init(&test->warnings, &ARRAYLIST_CREATE_ARGS_DEF());

    log_config_t log_config = LOG_CONFIG_CREATE_ARGS_DEF();
    log_config.panic_on_fatal = false;
    log_config.clock = &sys.clk;
    log_config.print_timestamp = true;
    log_config.threshold = LOG_DEBUG;
    component_log_init(&__log, &test, "ansi_log_test", &log_config);

    mem_start = mem->stats.total.available;


    // component_header2(&__log, "SIMPLE SEVERITY TESTS");

    // for (i = 0; i < 32; i++) {
    //     component_debug(&__log, "debug message %d", i);
    //     component_verbose(&__log, "verbose message %d", i);
    //     component_info(&__log, "info message %d", i);
    //     component_warn(&__log, "warning message %d", i);
    //     component_error(&__log, CODE_TEST_ERROR, "error message %d", i);
    //     component_fatal(&__log, CODE_TEST_ERROR, "fatal message %d", i);
    //     test->total += 6;
    // }
    // if (mem->stats.total.available != mem_start) {
    //     error(CODE_TEST_ERROR, "memory leak detected: %u bytes", mem_start - mem->stats.total.available);
    // }
    // cr_yieldx(test);


    // component_header2(&__log, "SMALL BLOB TESTS");
    // mem_start = mem->stats.total.available;
    
    // __run_blob_test(test, 256);
    // if (mem->stats.total.available != mem_start) {
    //     error(CODE_TEST_ERROR, "memory leak detected: %u bytes", mem_start - mem->stats.total.available);
    // }
    // cr_yieldx(test);


    // component_header2(&__log, "LARGE BLOB TESTS");
    // mem_start = mem->stats.total.available;

    // __run_blob_test(test, 640);
    // if (mem->stats.total.available != mem_start) {
    //     error(CODE_TEST_ERROR, "memory leak detected: %u bytes", mem_start - mem->stats.total.available);
    // }
    // cr_yieldx(test);

    // __run_blob_test(test, 1024);
    // if (mem->stats.total.available != mem_start) {
    //     error(CODE_TEST_ERROR, "memory leak detected: %u bytes", mem_start - mem->stats.total.available);
    // }
    // cr_yieldx(test);


    // component_header2(&__log, "ANSI STYLE TESTS");
    // mem_start = mem->stats.total.available;

    // ansi_log_t *ansi = &def_log.cli->ansi;
    // ansi->auto_flush = true;
    // ansi->auto_newline = true;

    // ansi_log_style_begin(ansi, ANSI_STYLE_NONE, ANSI_FG_BRIGHT_CYAN, ANSI_BG_BLACK);
    // ansi_log_print(ansi, "normal cyan on black");
    // ansi_log_style_end(ansi);

    // ansi_log_style_begin(ansi, ANSI_STYLE_BOLD, ANSI_FG_BRIGHT_CYAN, ANSI_BG_BLACK);
    // ansi_log_print(ansi, "bold cyan on black");
    // ansi_log_style_end(ansi);

    // ansi_log_style_begin(ansi, ANSI_STYLE_UNDERLINE, ANSI_FG_RGB(180, 10, 180), ANSI_BG_BRIGHT_YELLOW);
    // ansi_log_print(ansi, "underline rgb(180,10,180) on yellow");
    // ansi_log_style_end(ansi);

    // ansi_log_style_print(ansi, "bold italic 256(135) on bright white", ANSI_STYLE_BOLD ANSI_SEP ANSI_STYLE_ITALIC, ANSI_FG_256(135), ANSI_BG_BRIGHT_WHITE);

    // blob_t *blob1 = rand_blob(3, 8, MIN_CHAR, MAX_CHAR, true);
    // blob_t *blob2 = rand_blob(3, 8, MIN_CHAR, MAX_CHAR, true);
    // ansi_log_style_print(ansi, "how [%s](%u) about ansi with some random [%s](%u) injected %d format args %f float", 
    //     ANSI_STYLE_UNDERLINE, ANSI_FG_256(208), ANSI_BG_256(236), 
    //     blob1->buf, strlen(blob1->buf), blob2->buf, strlen(blob2->buf), rand_int32(-99999, 99999), randf());
    // blob_dispose(blob1);
    // blob_dispose(blob2);

    // ansi->auto_flush = false;
    // ansi->auto_newline = false;
    
    // if (mem->stats.total.available != mem_start) {
    //     error(CODE_TEST_ERROR, "memory leak detected: %u bytes", mem_start - mem->stats.total.available);
    // }
    // cr_yieldx(test);


    component_header2(&__log, "MARKDOWN STYLE TESTS");
    mem_start = mem->stats.total.available;

    component_markdown(&__log, LOG_VERBOSE, CODE_SUCCESS, "this is a *markdown* test");
    component_markdown(&__log, LOG_DEBUG, CODE_SUCCESS, "this is **bold text** and then not **and then bold again**");
    component_markdown(&__log, LOG_INFO, CODE_SUCCESS, "this is *italic text* and then not *and then italic again*");
    component_markdown(&__log, LOG_WARN, CODE_SUCCESS, "#1 this is an h1 heading 1.#");
    component_markdown(&__log, LOG_ERROR, CODE_SUCCESS, "##22 this is an h2 heading 22.##");
    component_markdown(&__log, LOG_FATAL, CODE_SUCCESS, "###333 this is an h3 heading 333.###");
    component_markdown(&__log, LOG_INFO, CODE_SUCCESS, "this is ~strikethrough~ test, but can ~~underline~~ things as well as maybe ~~~double underline~~~?");
    component_markdown(&__log, LOG_NONE, CODE_SUCCESS, "this is `a code block. i'm not sure how it will look\nprobably not good is my guess.\nbut who cares, am i right?`");
    component_markdown(&__log, LOG_NONE, CODE_SUCCESS, "this is a [Hyperlink Test](https://google.com) that should link to google.com.");

    if (mem->stats.total.available != mem_start) {
        error(CODE_TEST_ERROR, "memory leak detected: %u bytes", mem_start - mem->stats.total.available);
    }

    cr_endx(CODE_SUCCESS, test);
}
