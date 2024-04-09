#pragma once

#ifdef STM32F730R

#define GPIO_PORT_COUNT 5

#define GPIO_PORT1 GPIOA
#define GPIO_PORT2 GPIOB
#define GPIO_PORT3 GPIOC
#define GPIO_PORT4 GPIOD
#define GPIO_PORT5 GPIOH

typedef struct {
    board_t base;
    stm_gpio_port_t gpioa;
    stm_gpio_port_t gpiob;
    stm_gpio_port_t gpioc;
    stm_gpio_port_t gpiod;
    stm_gpio_port_t gpioh;
    stm_gpio_port_t *gpio[GPIO_PORT_COUNT];
} stm_board_t;

#endif