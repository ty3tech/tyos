#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <setjmp.h> 
#include "pico/stdlib.h"
#include "t3/core.h"

jmp_buf *_core_err_handler = NULL;
char _core_err_buffer[255];

static void handle_error(int retval) {
    if (_core_err_handler != NULL) {
        printf("jumping to err_handler: %i\n", _core_err_handler);
        longjmp(*_core_err_handler, retval);
    }
}

int set_error_handler(jmp_buf *buf) {
    _core_err_handler = buf;
    printf("err_handler set to: %i\n", _core_err_handler);
    return setjmp(*_core_err_handler);
}

void raise_error_msg(char *msg, ...) {
    va_list vl;
    va_start(vl, msg);
    void *a = va_arg(vl, void*);

    if (a == NULL) {
        printf("[ERROR] %s\n", msg);
    } else {
        int len = vsprintf(_core_err_buffer, msg, vl);
        printf("[ERROR] %.*s\n", len, _core_err_buffer);
    }

    va_end(vl);
    handle_error(-1);
}

void raise_error_type(int err_type) {
    // print_error_msg("ERROR[%i]", NULL);
    // handle_error(err_type);
}

void raise_error_type_msg(int err_type, char *msg, ...) {
    // va_list valist;
    // // va_start(valist, args);

    // print_error_msg("ERROR[%i]: %s");
    // handle_error(err_type);
}