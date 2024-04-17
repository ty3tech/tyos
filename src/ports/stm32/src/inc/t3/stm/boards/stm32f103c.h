#pragma once

#include "t3/stm/core.h"

#ifdef STM32F103C


// GPIO
#define GPIO_PORT_COUNT 4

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
(n == 0 ? USART1 : \
(n == 1 ? USART2 : \
(n == 2 ? USART3 : NULL)))


// TODO: could check first if usart is enabled, but not sure it does any harm to simply do it again
typedef unsigned char inst_num_t;

typedef struct {
    inst_num_t inst_num;
    USART_TypeDef *def_uart;
    pin_number_t rx_pin;
    pin_number_t tx_pin;
} uart_inst_def_t;

#define UART_INST_DEF(n) \
(n == 0 ? (uart_inst_def_t){ .inst_num = 0, .def_uart = USART1, .tx_pin = 9, .rx_pin = 10 } : \
(n == 1 ? (uart_inst_def_t){ .inst_num = 0, .def_uart = USART2, .tx_pin = 2, .rx_pin = 3 } : \
(n == 2 ? (uart_inst_def_t){ .inst_num = 0, .def_uart = USART3, .tx_pin = 25, .rx_pin = 26 } : (uart_inst_def_t){0})))

#define UART_ENABLE(n) \
if ((n) == 0) __HAL_RCC_USART1_CLK_ENABLE(); \
else if ((n) == 1) __HAL_RCC_USART2_CLK_ENABLE(); \
else if ((n) == 2) __HAL_RCC_USART3_CLK_ENABLE();

#define UART_GET_INST_NUM(inst) \
(inst == USART1 ? 0 : \
(inst == USART2 ? 1 : \
(inst == USART3 ? 2 : -1)))


typedef struct {
    board_t base;
    stm_gpio_port_t gpio1;
    stm_gpio_port_t gpio2;
    stm_gpio_port_t gpio3;
    stm_gpio_port_t gpio4;
    stm_gpio_port_t *gpio[GPIO_PORT_COUNT];
    uart_t uart[UART_INST_COUNT];
} stm_board_t;

#endif