#include "gtrpal_menu.h"
#include "t3/io/pins.h"
#include "t3/io/board.h"
#include "t3/log.h"
#include "t3/io/uart.h"
// #include "t3/avr/core.h"
// #include "t3/avr/board.h"

#include <avr/wdt.h>
// #include <avr/eeprom.h>
// #include <avr/interrupt.h>
#include <avr/io.h>
// #include <avr/pgmspace.h>
// #include <avr/sleep.h>
#include <util/delay.h>

#define pin1_val  ( (volatile packed_bool*)(&GPIOR0) )->f0
#define pin2_val  ( (volatile packed_bool*)(&GPIOR0) )->f1
#define pin3_val  ( (volatile packed_bool*)(&GPIOR0) )->f2

// avr_board_t board;
uart_t uart;
log_writer_t log_writer;
io_pin_t pin1;
io_pin_t pin2;
io_pin_t pin3;
volatile uint32_t loop_cnt = 0;
volatile uint8_t p1;
volatile uint8_t p2;
volatile uint8_t p3;

// #define uart board.uart0
// #define pin1 board.pb0
// #define pin2 board.pb1
// #define pin3 board.pb2

volatile bool is_running;

void disable_watchdog() {
    // __disable_interrupt();
    wdt_disable();
    /* Clear WDRF in MCUSR */
    MCUSR &= ~(1<<WDRF);
    /* Write logical one to WDCE and WDE */
    /* Keep old prescaler setting to prevent unintentional time-out */
    WDTCSR |= (1<<WDCE) | (1<<WDE);
    /* Turn off WDT */
    WDTCSR = 0x00;
    // __enable_interrupt();
}

int main(void) {
    disable_watchdog();

    log_init(true, &log_writer);
    uart_init(&uart, 0, STREAM_CAPS_READ | STREAM_CAPS_WRITE);
    stdin = uart.stream.input;
    stdout = uart.stream.output;
    stderr = uart.stream.output;

    
    debug("UART enabled, initializing board");

    // board.base.impl = &board;
    // board_init(&board.base);


    is_running = true;

    debug("initializing pins");

    hal_board_init_io_pin(NULL, &pin1, 8, true);
    pin1.output_mode(&pin1, true, true);
    debug("pin1 initialized");

    hal_board_init_io_pin(NULL, &pin2, 9, true);
    pin1.output_mode(&pin2, true, true);
    debug("pin2 initialized");

    hal_board_init_io_pin(NULL, &pin3, 10, true);
    pin1.output_mode(&pin3, true, true);
    debug("pin3 initialized");

    pin1.value.set(&pin1, false);
    pin2.value.set(&pin2, false);
    pin3.value.set(&pin3, false);
    _delay_ms(500);
    board_print_size();

    // debug("calculating sizes");
    // uint32_t base = sizeof(board_t);
    // uint32_t pins = (sizeof(io_pin_t) * BOARD_PIN_COUNT) + (sizeof(io_pin_t*) * BOARD_PIN_COUNT);
    // uint32_t adc = (sizeof(input_adc_t) * BOARD_ADC_COUNT) + (sizeof(input_adc_t*) * BOARD_ADC_COUNT);
    // uint32_t uart = (sizeof(uart_t) * BOARD_UART_COUNT) + (sizeof(uart_t*) * BOARD_UART_COUNT);
    
    // debug("base: %i bytes", base);
    // debug("pins: %i bytes", pins);
    // debug("adc: %i bytes", adc);
    // debug("uart: %i bytes", uart);
    // debug("total: %i bytes", base + pins + adc + uart);

    while (is_running) {
        debug("hello avr fucker %i", loop_cnt);

        pin1_val = (loop_cnt % 2) == 0;
        pin2_val = (loop_cnt % 3) == 0;
        pin3_val = (loop_cnt % 4) == 0;

        debug("2=%i", pin1_val);
        debug("3=%i", pin2_val);
        debug("4=%i", pin3_val);

        hal_io_pin_write(&pin1, p1);
        hal_io_pin_write(&pin2, p2);
        hal_io_pin_write(&pin3, p3);
        
        _delay_ms(500);

        loop_cnt++;
        // if (i > 100) {
        //     i = 0;
        // }
    }
}
