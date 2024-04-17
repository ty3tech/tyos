#pragma once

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