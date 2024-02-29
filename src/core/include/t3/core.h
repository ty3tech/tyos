#pragma once

#include <stdlib.h>
#include <setjmp.h>
#include "pico/stdlib.h"

bool set_error_handler(jmp_buf *buf);
void raise_error_msg(char *msg, ...);
void raise_error_type(int err_type);
void raise_error_type_msg(int err_type, char *msg, ...);