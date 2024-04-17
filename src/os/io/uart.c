#include "t3/io/uart.h"


uart_t *uart_init(uart_t *self, uint8_t port, stream_caps_t caps) {
    hal_uart_init(self, port, caps);
    return self;
}