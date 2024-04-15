#pragma once

#include "t3/stm/core.h"

#ifdef STM32F103C


// GPIO
#define GPIO_PORT_COUNT 2

#define GPIO_PORT1 GPIOA
#define GPIO_PORT2 GPIOB
#define GPIO_PORT3 GPIOC
#define GPIO_PORT4 GPIOD


#define GPIO_PORT1_PIN_COUNT 16
#define GPIO_PORT2_PIN_COUNT 16
#define GPIO_PORT3_PIN_COUNT 3
#define GPIO_PORT4_PIN_COUNT 2

#define GPIO_PORT(n) \
    ((n) == 0 ? GPIO_PORT1 : \
    ((n) == 1 ? GPIO_PORT2 : \
    ((n) == 2 ? GPIO_PORT3 : \
    ((n) == 3 ? GPIO_PORT4 : NULL))))
#define GPIO_PORT_PINS(n) \
    ((n) == 0 ? GPIO_PORT1_PIN_COUNT : \
    ((n) == 1 ? GPIO_PORT2_PIN_COUNT : \
    ((n) == 2 ? GPIO_PORT3_PIN_COUNT : \
    ((n) == 3 ? GPIO_PORT4_PIN_COUNT : 0))))



// UART
#define UART_INST_COUNT 3

#define UART_INST(n) \
(n == 0 ? USART1 : (n == 1 ? USART2 : (n == 2 ? USART3 : NULL)))


typedef struct __stm_board {
    board_t base;
    stm_gpio_port_t gpio1;
    stm_gpio_port_t gpio2;
    stm_gpio_port_t gpio3;
    stm_gpio_port_t gpio4;
    // stm_gpio_port_t gpio_port5;
    stm_gpio_port_t *gpio[GPIO_PORT_COUNT];
} stm_board_t;

#endif