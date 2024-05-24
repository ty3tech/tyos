#pragma once

#include "t3/io/uart.h"
#include "t3/io/irq.h"

#define PICO_UART_DEFAULT_CRLF 0
#define PICO_UART_ENABLE_CRLF_SUPPORT 0

code_t uart_irq_rx_enable(irq_t *irq, bool enabled);
// code_t uart_irq_rx_disable(irq_t *irq);
