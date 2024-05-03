#pragma once

#include "t3/core.h"
#include "t3/hal/uart.h"


void uart_reset(uart_t *self);
uart_t *uart_init_inst(uart_t *self, inst_num_t inst_num, uart_config_t *config);