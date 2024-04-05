#pragma once

#include "t3/io/board.h"
#include "t3/stm/gpio.h"

#define GPIO_PORT_COUNT 5


typedef struct {
    board_t base;
    stm_gpio_port_t gpioa;
    stm_gpio_port_t gpiob;
    stm_gpio_port_t gpioc;
    stm_gpio_port_t gpiod;
    stm_gpio_port_t gpioh;
    stm_gpio_port_t *gpio[GPIO_PORT_COUNT];
} stm_board_t;

void stm_board_init(stm_board_t *self);
struct __io_pin *hal_board_init_io_pin(struct __board *self, struct __io_pin *pin, pin_number_t pin_num);