// https://www.appelsiini.net/2011/simple-usart-with-avr-libc/

#include "t3/avr/core.h"
#include "t3/hal/uart.h"
#include "t3/avr/uart.h"
#include <util/setbaud.h>



int uart_write_byte(char b, FILE *stream) {
    if (stream != NULL) {
        loop_until_bit_is_set(UCSR0A, UDRE0); // register empty
        UDR0 = b;
        // loop_until_bit_is_set(UCSR0A, TXC0); // or transmission ready
        return 1;
    } else {
        return -1;
    }
}

int uart_read_byte(FILE *stream) {
    if (stream != NULL) {
        loop_until_bit_is_set(UCSR0A, RXC0); // data exists
        return UDR0;
    } else {
        return -1;
    }
}

int __stream_read_byte(stream_t *self) {
    return uart_read_byte(self->input);
}

int __stream_write_byte(stream_t *self, uint8_t byte) {
    return uart_write_byte(byte, self->output);
}

// FILE uart_output = FDEV_SETUP_STREAM(uart_write_byte, NULL, _FDEV_SETUP_WRITE);
// FILE uart_input = FDEV_SETUP_STREAM(NULL, uart_read_byte, _FDEV_SETUP_READ);

// TODO: macros for selecting UART0/1

void hal_uart_init(uart_t *self, uint8_t inst, stream_caps_t caps) {
    // UBRR0L = UBRRL_VALUE;
    // UBRR0H = UBRRH_VALUE;
    // UCSR0A = _BV(U2X0);		/* improves baud rate error @ F_CPU = 1 MHz */
    // UCSR0B = _BV(TXEN0)|_BV(RXEN0); /* tx/rx enable, rx complete intr */
    // UCSR0C = (3 << UCSZ00); // 8-bits
    
    UBRR0L = UBRRL_VALUE;
    UBRR0H = UBRRH_VALUE;

#if USE_2X
    UCSR0A = _BV(U2X0);
#else
    UCSR0A &= ~(_BV(U2X0));
#endif

    // TODO: use enums to configure
    // UCSR0C = _BV(UCSZ01) | _BV(UCSZ00); // set frame params (8-bit)
    UCSR0C = (3 << UCSZ00); // 8-bits

    // if (caps & STREAM_CAPS_READ == STREAM_CAPS_READ) {
    //     UCSR0B |= _BV(RXEN0); // enable TX and RX
    //     self->stream.read_byte = &__avr_uart_read_byte;
    // }
    // if (caps & STREAM_CAPS_WRITE == STREAM_CAPS_WRITE) {
    //     UCSR0B |= _BV(TXEN0); // enable TX and RX
    //     self->stream.write_byte = &__avr_uart_write_byte;
    // }

    UCSR0B = _BV(TXEN0) | _BV(RXEN0); // enable TX and RX

    self->stream.read_byte = &__stream_read_byte;
    self->stream.input = &uart_input;
    self->stream.write_byte = &__stream_write_byte;
    self->stream.output = &uart_output;
    self->caps = caps;
    self->inst_num = inst;
    self->stream.impl = self;
}


// . If the Data Register Empty interrupt is
// utilized, the interrupt routine writes the data into the buffer

