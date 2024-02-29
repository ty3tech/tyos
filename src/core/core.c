#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <setjmp.h> 
#include "pico/stdlib.h"
#include "t3/core.h"

static jmp_buf *err_handler;

static void print_error_msg(char *msg, ...) {
        va_list valist;
    char buffer[255];
    
    snprintf(buffer, sizeof(buffer), msg, valist);
}

static void handle_error(int retval) {
    if (err_handler != NULL) {
        longjmp(*err_handler, retval);
    }
}

bool set_error_handler(jmp_buf *buf) {
    err_handler = buf;
    printf("err_handler set to %i", buf);
    return setjmp(*buf) != 0;
}

void raise_error_msg(char *msg, ...) {
    va_list valist;
    print_error_msg(msg, valist);
    handle_error(-1);
}

void raise_error_type(int err_type) {
    print_error_msg("ERROR[%i]");
    handle_error(err_type);
}

void raise_error_type_msg(int err_type, char *msg, ...) {
    va_list valist;
    print_error_msg("ERROR[%i]: %s", valist);
    handle_error(err_type);
}