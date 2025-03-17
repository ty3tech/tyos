#pragma once

#include "t3/core.h"
#include "t3/hal/uart.h"

#if HAL_CAPS(UART)

void uart_reset(uart_t *self, inst_num_t inst_num);
code_t uart_init_inst(uart_t *self, inst_num_t inst_num);
// activates the UART instance for use if it is initialized, and not already active
code_t uart_activate(uart_t *self, io_pin_t *tx, io_pin_t *rx, uart_config_t *cfg);
code_t uart_trigger_event(uart_t *self, uart_event_t event, len_t total_bytes, code_t result);
void uart_def_config(uart_config_t *config, inst_num_t inst_num);
void uart_configure(uart_t *self);
bool uart_can_read(uart_t *self);
bool uart_can_write(uart_t *self);
code_t uart_irq_enable(uart_t *self, bool enable_tx, bool enable_rx);

#endif
