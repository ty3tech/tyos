#pragma once

#include "t3/core.h"
#include "t3/io/pins.h"
#include "t3/io/cpu.h"
#include "t3/io/irq.h"
// #include "t3/io/uart.h"
#include "t3/hal/board.h"
#include "t3/hal/claims.h"


extern board_t *BOARD_INST;


code_t hw_claims_request_any(hw_claims_t *self, inst_num_t *claim_out);
code_t hw_claims_request(hw_claims_t *self, inst_num_t inst_num);
code_t hw_claims_release(hw_claims_t *claims, inst_num_t inst_num);
len_t hw_claims_available_count(hw_claims_t *claims);
len_t hw_claims_consumed_count(hw_claims_t *claims);
void hw_claims_print(hw_claims_t *claims, bool claimed, bool available);

board_t *board_get_inst();
board_t *board_create();
code_t board_init(board_t *board, bool init_gpio);
cpu_core_t *board_get_cpu_core(board_t *self, inst_num_t core_num);
cpu_core_t *board_get_current_cpu_core(board_t *self);
uart_t *board_get_uart(board_t *self, inst_num_t inst_num);
spi_t *board_get_spi(board_t *self, inst_num_t inst_num);
i2c_t *board_get_i2c(board_t *self, inst_num_t inst);
input_adc_t *board_get_adc(board_t *self, inst_num_t inst_num);
io_pin_t *board_get_pin(board_t *self, pin_number_t pin_num);
io_pin_t * board_claim_pin(board_t *self, pin_number_t pin_num);
code_t board_try_claim_pin(board_t *self, pin_number_t pin_num, io_pin_t *out_pin);
bool board_can_claim_pin(board_t *self, pin_number_t pin_num);
code_t board_claim_dma_ch(board_t *self, inst_num_t inst_num, dma_channel_t **dma_out);
code_t board_claim_available_dma_ch(board_t *board, dma_channel_t **dma_out);
code_t board_release_dma_ch(board_t *self, inst_num_t inst_num);
irq_t *board_get_irq(board_t *self, inst_num_t inst_num);
irq_t *board_get_irq_type(board_t *self, irq_type_t type, inst_num_t sub_inst_num);
irq_t *board_get_gpio_irq(board_t *self, pin_number_t pin_num);
irq_mask_tr board_get_irq_user_mask(board_t *self);
irq_mask_tr board_get_irq_hardware_mask(board_t *self);

// io_pin_t *board_init_io_pin(board_t *self, io_pin_t *pin, pin_number_t pin_num, bool active_high);
void board_print_size();
