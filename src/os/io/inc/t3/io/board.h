#pragma once

#include "t3/core.h"
#include "t3/io/pins.h"
// #include "t3/io/uart.h"
#include "t3/hal/board.h"


board_t *board_create();
code_t board_init(board_t *board, bool init_gpio);
io_pin_t *board_get_pin(board_t *self, pin_number_t pin_num);
uart_t *board_get_uart(board_t *self, inst_num_t inst_num);
spi_t *board_get_spi(board_t *self, inst_num_t inst_num);
input_adc_t *board_get_adc(board_t *self, inst_num_t inst_num);
code_t board_claim_dma_ch(board_t *self, inst_num_t inst_num, dma_channel_t **dma_out);
code_t board_claim_available_dma_ch(board_t *board, dma_channel_t **dma_out);
code_t board_release_dma_ch(board_t *self, inst_num_t inst_num);
// io_pin_t *board_init_io_pin(board_t *self, io_pin_t *pin, pin_number_t pin_num, bool active_high);
void board_print_size();
