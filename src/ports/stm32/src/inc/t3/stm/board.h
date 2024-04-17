#pragma once

#include "t3/io/board.h"
#include "t3/stm/gpio.h"



typedef struct {
  GPIO_TypeDef *port;
  stm_pin_mask_t pin_mask;
  pin_number_t pin_count;
  pin_number_t pin_start;
  io_pin_t *pins;
} stm_gpio_port_t;


typedef struct {
  stm_gpio_port_t *port;
  pin_number_t pin_num;
  stm_pin_mask_t pin_mask;
} stm_board_gpio_result_t;


#include BOARD_INC

extern stm_board_t stm_board_inst;


void stm_board_init(stm_board_t *self);
// stm_board_gpio_result_t stm_board_get_gpio(struct __stm_board *self, pin_number_t pin_num);
stm_gpio_result_t stm_get_gpio(pin_number_t pin_num);


