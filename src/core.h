#pragma once

// #include <stdlib.h>
// #include "pico/stdlib.h"

void raise_error_msg(char *msg, ...);
void raise_error_type(uint err_type);
void raise_error_type_msg(uint err_type, char *msg, ...);