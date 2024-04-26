#include "t3/io/uart.h"


uart_t *uart_initialize(uart_t *self, inst_num_t inst_num, uart_config_t *config) {
    int code = hal_uart_init(self, inst_num, config);
    if (code == 0) {
        return self;
    } else {
        raise_error_msgf("uart%i failed to initialize with error code: %i", inst_num, code);
        return NULL;
    }
}