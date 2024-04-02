#include "t3/io/board.h"
#include "t3/log.h"


//**** BOARD FUNCTIONS ****//
void board_init(board_t *self) {
#ifdef BOARD_PIN_COUNT
    self->io_pin_cnt = BOARD_PIN_COUNT;
    self->adc_pin_cnt = BOARD_ADC_COUNT;
    self->dac_pin_cnt = BOARD_DAC_COUNT;
    self->spi_bus_cnt = BOARD_SPI_COUNT;
    self->i2c_bus_cnt = BOARD_I2C_COUNT;
    self->uart_cnt = BOARD_UART_COUNT;

    hal_board_init(self);
#else
#error "Board specifications must be defined"
#endif
}

io_pin_t *board_init_io_pin(board_t *self, io_pin_t *pin, pin_number_t pin_num, bool active_high) {
    io_pin_init(pin, self, pin_num, active_high);
    pin->value.get = &io_pin_get_value;
    pin->value.set = &io_pin_set_value;
    pin->input_mode = &io_pin_input;
    pin->output_mode = &io_pin_output;
    hal_io_pin_init(pin->pin_num);
    return pin;
}

void board_print_size() {
    printf("calculating sizes");
    uint32_t base = sizeof(board_t);
    uint32_t pins = (sizeof(io_pin_t) * BOARD_PIN_COUNT) + (sizeof(io_pin_t*) * BOARD_PIN_COUNT);
    uint32_t adc = (sizeof(input_adc_t) * BOARD_ADC_COUNT) + (sizeof(input_adc_t*) * BOARD_ADC_COUNT);
    uint32_t uart = (sizeof(uart_t) * BOARD_UART_COUNT) + (sizeof(uart_t*) * BOARD_UART_COUNT);
    
    printf("base: %i bytes", base);
    printf("pins: %i bytes", pins);
    printf("adc: %i bytes", adc);
    printf("uart: %i bytes", uart);
    printf("total: %i bytes", base + pins + adc + uart);
}