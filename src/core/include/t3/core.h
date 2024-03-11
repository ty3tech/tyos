#pragma once

#include <stdlib.h>
#include <stdio.h>
#include <setjmp.h>
#include "pico.h"
#include "pico/stdlib.h"

int set_error_handler(jmp_buf *buf);
void raise_error_msg(char *msg, ...);
void raise_error_type(int err_type);
void raise_error_type_msg(int err_type, char *msg, ...);
void *talloc(size_t size);
void *tfree(void *obj, size_t size);
