#include "t3/pico/core.h"
#include "t3/hal/uart.h"
#include "hardware/uart.h"


#define UART_INST(n) \
(n == 0 ? uart0 : \
(n == 1 ? uart1 : NULL))


int hal_uart_init(uart_t *self, inst_num_t inst_num, serial_config_t *config) {
    uart_inst_t *inst = UART_INST(inst_num);

    if (!uart_is_enabled(inst)) {
        raise_error_msgf("uart%i is not enabled", inst_num);
        return -1;
    } else {
        self->impl = inst;
        self->config = config;
        self->baud_actual = uart_init(inst, config->baud);
        self->inst_num = inst_num;
        
        // TODO: 
        if (config->bit_size != SERIAL_BIT_SIZE_8 || 
            config->parity != SERIAL_PARITY_NONE || 
            config->stop_bits != SERIAL_STOP_BITS_1) {
            uart_set_format(inst, config->bit_size, config->stop_bits, (uart_parity_t)config->parity);
        }

        return 0;
    }
}