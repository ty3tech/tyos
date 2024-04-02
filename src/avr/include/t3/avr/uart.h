#pragma once

#include <avr/io.h>

// #define F_CPU 16000000UL
// #define BAUD 115200

int uart_write_byte(char b, FILE *stream);
int uart_read_byte(FILE *stream);

FILE uart_output = FDEV_SETUP_STREAM(uart_write_byte, NULL, _FDEV_SETUP_WRITE);
FILE uart_input = FDEV_SETUP_STREAM(NULL, uart_read_byte, _FDEV_SETUP_READ);