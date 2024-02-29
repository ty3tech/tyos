#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <setjmp.h> 
#include "pico/stdlib.h"
#include "t3/core.h"

static jmp_buf *err_handler;
static char buffer[255];

static void print_error_msg(char *msg, ...) {
    va_list valist;
    char buffer[255];
    
    snprintf(buffer, sizeof(buffer), msg);
}

static void handle_error(int retval) {
    if (err_handler != NULL) {
        longjmp(*err_handler, retval);
    }
}

bool set_error_handler(jmp_buf *buf) {
    err_handler = buf;
    printf("err_handler set to %i\n", buf);
    return setjmp(*buf) != 0;
}

void raise_error_msg(char *msg, ...) {
    va_list vl;
    va_start(vl, msg);
    // printf("ERROR: %s\n", msg);
    // int len = vsnprintf(buffer, sizeof(buffer), msg, vl);
    void *a = va_arg(vl, void*);

    if (a == NULL) {
        printf("[ERROR] %s\n", msg);
    } else {
        int len = vsprintf(buffer, msg, vl);
        printf("[ERROR] %.*s\n", len, buffer);
        // vprintf(msg, vl);
    }

    // snprintf(buffer, len, )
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