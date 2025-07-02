#pragma once


#include "t3/core.h"
#include "t3/containers/hashtable.h"



#define CR_STATE_INIT 0
#define CR_STATE_DISPOSED -1

#define CR_CODE_


// TODO: a type of cr_t that is reusable and doesn't automaticllay dispose itself when finished
// if coroutines are used frequently or in a loop, it would be more efficient to reuse the same instance
// and not alloc/free each time


#define cr_context(_type, _var) _type *_var; if (hashtable_contains_key(&cr->context, #_var)) { _var = hashtable_get(&cr->context, #_var); } else { _var = MALLOC0(sizeof(_type)); hashtable_insert(&cr->context, #_var, _var); }
#define cr_contexte() cr_context(cr_context_empty_t, _empty)
#define cr_contextf(_type, _var, _fn) cr->fn = _fn; _type *_var; if (hashtable_contains_key(&cr->context, #_var)) { _var = hashtable_get(&cr->context, #_var); } else { _var = MALLOC0(sizeof(_type)); hashtable_insert(&cr->context, #_var, _var); }
#define cr_contextfe(_fn) cr_contextf(cr_context_empty_t, _empty, _fn)
#define cr_begin() switch (cr->state) { case 0:
#define cr_yieldx(_x) do { cr->state = __LINE__; return _x; case __LINE__:; } while (0)
#define cr_yield() cr_yieldx(CODE_IN_PROGRESS)
#define cr_endc(_result) } cr->result = _result; cr_dispose(cr); return _result
#define cr_endv(_value) } cr->result = CODE_SUCCESS; cr_dispose(cr); return _value
#define cr_endcv(_result, _value) } cr->result = _result; cr_dispose(cr); return _value
#define cr_end() cr_endc(CODE_SUCCESS)


typedef struct __cr {
    int state;
    code_t result;
    hashtable_t context;
    bool allocd;
    code_t (*fn)(struct __cr *cr);
} cr_t;

typedef void *cr_context_empty_t;


// WARNING: allocs
cr_t *cr_create();
void cr_reset(cr_t *cr);
void cr_init(cr_t *cr);
bool cr_is_finished(cr_t *cr);
void cr_dispose(cr_t *cr);

ptr_t cr_context_alloc(cr_t *cr, void *key, size_t data_size);
uint32_t *cr_context_uint32(cr_t *cr, void *key, uint32_t init_value);
uint8_t *cr_context_uint8(cr_t *cr, void *key, uint8_t init_value);



/*
    USAGE: 
    cr_context to create a strongly-typed context variable for the coroutine
    cr_begin to start the coroutine
    cr_yield to pause the coroutine
    cr_yieldx to pause the coroutine and return a value
    cr_end to end the coroutine with a code
    cr_endx to end the coroutine with a code and return a value



======== EXAMPLE:

typedef struct {
    debug_name();
    len_t passed;
    len_t failed;
    len_t total;
    len_t skipped;
    arraylist_t errors;
    arraylist_t warnings;
} unit_test_t;

unit_test_t *run_test_ansi_log(cr_t *cr) {
    int i = 0;
    cr_context(unit_test_t, test);

    len_t mem_start = mem->stats.total.available;
    cr_begin();

    arraylist_init(&test->errors, &ARRAYLIST_CONFIG());
    arraylist_init(&test->warnings, &ARRAYLIST_CONFIG());

    log_config_t log_config = LOG_CONFIG();
    log_config.panic_on_fatal = false;
    log_config.clock = &sys.clk;
    log_config.print_timestamp = true;
    log_config.threshold = LOG_DEBUG;
    component_log_init(&__log, &test, "ansi_log_test", &log_config);

    mem_start = mem->stats.total.available;

    component_header2(&__log, "SIMPLE SEVERITY TESTS");

    for (i = 0; i < 32; i++) {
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


    component_header2(&__log, "SMALL BLOB TESTS");
    mem_start = mem->stats.total.available;
    
    __run_blob_test(test, 256);
    if (mem->stats.total.available != mem_start) {
        error(CODE_TEST_ERROR, "memory leak detected: %u bytes", mem_start - mem->stats.total.available);
    }
    cr_yieldx(test);


    component_header2(&__log, "LARGE BLOB TESTS");
    mem_start = mem->stats.total.available;

    __run_blob_test(test, 640);
    if (mem->stats.total.available != mem_start) {
        error(CODE_TEST_ERROR, "memory leak detected: %u bytes", mem_start - mem->stats.total.available);
    }
    cr_yieldx(test);

    __run_blob_test(test, 1024);
    if (mem->stats.total.available != mem_start) {
        error(CODE_TEST_ERROR, "memory leak detected: %u bytes", mem_start - mem->stats.total.available);
    }
    cr_yieldx(test);


    component_header2(&__log, "ANSI STYLE TESTS");
    mem_start = mem->stats.total.available;

    ansi_log_t *ansi = NULL;
    if (def_log()->type == LOG_WRITER_TYPE_CLI) {
        icli_log_writer_t *cli_log = def_log();
        ansi = &cli_log->cli->ansi;
    } else {
        error(CODE_TEST_FAIL, "def_log no longer supports CLI or ANSI");
    }

    if (ansi != NULL) {
        ansi->auto_flush = true;
        ansi->auto_newline = true;

        ansi_log_style_begin(ansi, ANSI_STYLE_NONE, ANSI_FG_BRIGHT_CYAN, ANSI_BG_BLACK);
        ansi_log_print(ansi, "normal cyan on black");
        ansi_log_style_end(ansi);

        ansi_log_style_begin(ansi, ANSI_STYLE_BOLD, ANSI_FG_BRIGHT_CYAN, ANSI_BG_BLACK);
        ansi_log_print(ansi, "bold cyan on black");
        ansi_log_style_end(ansi);

        ansi_log_style_begin(ansi, ANSI_STYLE_UNDERLINE, ANSI_FG_RGB(180, 10, 180), ANSI_BG_BRIGHT_YELLOW);
        ansi_log_print(ansi, "underline rgb(151, 74, 151) on yellow");
        ansi_log_style_end(ansi);

        ansi_log_style_print(ansi, "bold italic 256(135) on bright white", ANSI_STYLE_BOLD ANSI_SEP ANSI_STYLE_ITALIC, ANSI_FG_256(135), ANSI_BG_BRIGHT_WHITE);

        blob_t *blob1 = rand_blob(3, 8, MIN_CHAR, MAX_CHAR, true);
        blob_t *blob2 = rand_blob(3, 8, MIN_CHAR, MAX_CHAR, true);
        ansi_log_style_print(ansi, "how [%s](%u) about ansi with some random [%s](%u) injected %d format args %f float", 
            ANSI_STYLE_UNDERLINE, ANSI_FG_256(208), ANSI_BG_256(236), 
            blob1->buf, strlen(blob1->buf), blob2->buf, strlen(blob2->buf), rand_range32(-99999, 99999), randf());
        blob_dispose(blob1);
        blob_dispose(blob2);

        ansi->auto_flush = false;
        ansi->auto_newline = false;
        
        if (mem->stats.total.available != mem_start) {
            error(CODE_TEST_ERROR, "memory leak detected: %u bytes", mem_start - mem->stats.total.available);
        }
        cr_yieldx(test);
    }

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

*/
