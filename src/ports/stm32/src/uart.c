#include "t3/hal/uart.h"
#include "t3/stm/core.h"
#include "t3/stm/board.h"
#include "t3/stm/gpio.h"
#include "t3/stm/uart.h"


UART_HandleTypeDef *def_uart = NULL;

void t3_hal_uart_init(uart_t *self, uint8_t inst, stream_caps_t caps) {
    UART_HandleTypeDef *stm_uart = talloc(sizeof(UART_HandleTypeDef));
    stm_uart->Instance = UART_INST(inst); // uart_inst[inst];
    stm_uart->Init.BaudRate = 115200;
    stm_uart->Init.WordLength = UART_WORDLENGTH_8B;
    stm_uart->Init.StopBits = UART_STOPBITS_1;
    stm_uart->Init.Parity = UART_PARITY_NONE;
    stm_uart->Init.Mode = UART_MODE_TX_RX;
    stm_uart->Init.HwFlowCtl = UART_HWCONTROL_NONE;
    stm_uart->Init.OverSampling = UART_OVERSAMPLING_16;
    
    if (HAL_UART_Init(stm_uart) != HAL_OK)
    {
        Error_Handler();
    }

    def_uart = stm_uart;

    self->impl = stm_uart->Instance;
    self->port = inst;
    self->caps = caps;
    self->stream.impl = stm_uart;
}

#ifdef __GNUC__
#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
#else
#define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
#endif

PUTCHAR_PROTOTYPE
{
  if (def_uart != NULL) {
    HAL_UART_Transmit(def_uart, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
  }
  return ch;
}


void HAL_UART_MspInit(UART_HandleTypeDef* uartHandle)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  if(uartHandle->Instance==USART2)
  {
  /* USER CODE BEGIN USART2_MspInit 0 */

  /* USER CODE END USART2_MspInit 0 */
    /* USART2 clock enable */
    __HAL_RCC_USART2_CLK_ENABLE();

    __HAL_RCC_GPIOA_CLK_ENABLE();
    /**USART2 GPIO Configuration
    PA2     ------> USART2_TX
    PA3     ------> USART2_RX
    */
    GPIO_InitStruct.Pin = GPIO_PIN_2;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* USART2 interrupt Init */
    HAL_NVIC_SetPriority(USART2_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(USART2_IRQn);
  /* USER CODE BEGIN USART2_MspInit 1 */

  /* USER CODE END USART2_MspInit 1 */
  }
}

void HAL_UART_MspDeInit(UART_HandleTypeDef* uartHandle)
{
  if(uartHandle->Instance==USART2)
  {
  /* USER CODE BEGIN USART2_MspDeInit 0 */

  /* USER CODE END USART2_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_USART2_CLK_DISABLE();

    /**USART2 GPIO Configuration
    PA2     ------> USART2_TX
    PA3     ------> USART2_RX
    */
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_2|GPIO_PIN_3);

    /* USART2 interrupt Deinit */
    HAL_NVIC_DisableIRQ(USART2_IRQn);
  /* USER CODE BEGIN USART2_MspDeInit 1 */

  /* USER CODE END USART2_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */
