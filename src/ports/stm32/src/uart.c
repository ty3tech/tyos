#include "t3/hal/uart.h"
#include "t3/stm/core.h"
#include "t3/stm/board.h"
#include "t3/stm/gpio.h"
#include "t3/stm/uart.h"
#include "stm32f1xx_hal_uart.h"


UART_HandleTypeDef *def_uart = NULL;
UART_HandleTypeDef huart[UART_INST_COUNT];

void stm_uart_init() {
    __HAL_RCC_USART1_CLK_ENABLE();
    // __HAL_RCC_USART2_CLK_ENABLE();
    // __HAL_RCC_USART3_CLK_ENABLE();
}

void t3_hal_uart_init(uart_t *self, inst_num_t inst_num, stream_caps_t caps) {
    // if (!__HAL_RCC_USART1_IS_CLK_ENABLED()) {
    //     __HAL_RCC_USART1_CLK_ENABLE();
    // }
    uart_inst_def_t inst_def = UART_INST_DEF(inst_num);
    if (inst_def.def_uart == NULL) {
        fatal_error("unknown UART inst: %i", inst_num);
    }

    // stm_uart_init();

    // UART_ENABLE(inst);
    // uart_init.Instance = UART_INST(inst); // uart_inst[inst];
    huart[inst_num].Instance = USART1; // uart_inst[inst];
    huart[inst_num].Init.BaudRate = 115200;
    huart[inst_num].Init.WordLength = UART_WORDLENGTH_8B;
    huart[inst_num].Init.StopBits = UART_STOPBITS_1;
    huart[inst_num].Init.Parity = UART_PARITY_NONE;
    huart[inst_num].Init.Mode = UART_MODE_TX_RX;
    huart[inst_num].Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart[inst_num].Init.OverSampling = UART_OVERSAMPLING_16;
    huart[inst_num].gState = HAL_UART_STATE_RESET;

    if (def_uart == NULL) {
        def_uart = &huart[inst_num];
    }
    
    self->impl = &huart[inst_num];
    self->port = inst_num;
    self->caps = caps;
    self->stream.impl = &huart[inst_num];
    
    if (HAL_UART_Init(&huart[inst_num]) != HAL_OK) {
        fatal_error("failed to init uart%i", inst_num);
    }
}



void HAL_UART_MspInit(UART_HandleTypeDef *huart) {
    if (huart != NULL) {
        stm_uart_init();

        inst_num_t inst_num = UART_GET_INST_NUM(huart->Instance);
        uart_inst_def_t inst_def = UART_INST_DEF(inst_num);

        GPIO_InitTypeDef gpio_init = {0};

        stm_gpio_result_t tx_pin = stm_gpio_get_pin(inst_def.tx_pin);
        stm_gpio_result_t rx_pin = stm_gpio_get_pin(inst_def.rx_pin);
        gpio_init.Pin = tx_pin.pin_mask;
        gpio_init.Mode = GPIO_MODE_AF_PP;
        gpio_init.Speed = GPIO_SPEED_FREQ_HIGH;
        HAL_GPIO_Init(tx_pin.port, &gpio_init);

        gpio_init.Pin = rx_pin.pin_mask;
        gpio_init.Mode = GPIO_MODE_INPUT;
        gpio_init.Pull = GPIO_NOPULL;
        HAL_GPIO_Init(rx_pin.port, &gpio_init);
    }
}
// #ifdef __GNUC__
// #define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
// #else
// #define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
// #endif

// PUTCHAR_PROTOTYPE
// {
//   if (def_uart.Instance != NULL) {
//     HAL_UART_Transmit(&def_uart, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
//   }
//   return ch;
// }

