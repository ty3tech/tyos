#pragma once

#include "t3/core.h"
#include "t3/hal/uart.h"


uart_t *uart_initialize(uart_t *self, inst_num_t inst_num, uart_config_t *config);