#pragma once

#include "t3/io/board.h"
#include "t3/stm/gpio.h"

// typedef struct {
//     board_t base;
//     stm_gpio_port_t gpioa;
//     stm_gpio_port_t gpiob;
//     stm_gpio_port_t gpioc;
//     stm_gpio_port_t gpiod;
//     stm_gpio_port_t gpioh;
//     stm_gpio_port_t *gpio[GPIO_PORT_COUNT];
// } stm_board_t;

struct __stm_board;

typedef struct {
  GPIO_TypeDef *port;
  uint16_t pin_mask;
  pin_number_t pin_count;
  pin_number_t pin_start;
  io_pin_t *pins;
} stm_gpio_port_t;


typedef struct {
  stm_gpio_port_t *port;
  pin_number_t pin_num;
  pin_number_t pin_mask;
} stm_board_gpio_result_t;


void stm_board_init(struct __stm_board *self);
// stm_board_gpio_result_t stm_board_get_gpio(struct __stm_board *self, pin_number_t pin_num);
stm_gpio_result_t stm_get_gpio(pin_number_t pin_num);

#include BOARD_INC

