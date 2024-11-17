#include "t3/core/time.h"
#include "t3/hal/uart.h"
#include "t3/stm/core.h"
#include "t3/stm/board.h"
#include "t3/stm/gpio.h"
#include "t3/stm/uart.h"
#include "stm32f1xx_hal_uart.h"


static UART_HandleTypeDef *def_uart = NULL;
static UART_HandleTypeDef huart[UART_INST_COUNT];
UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;
UART_HandleTypeDef huart3;


static void __UART_SetConfig(UART_HandleTypeDef *huart)
{
  uint32_t tmpreg;
  uint32_t pclk;

  /* Check the parameters */
//   assert_param(IS_UART_BAUDRATE(huart->Init.BaudRate));
//   assert_param(IS_UART_STOPBITS(huart->Init.StopBits));
//   assert_param(IS_UART_PARITY(huart->Init.Parity));
//   assert_param(IS_UART_MODE(huart->Init.Mode));

  /*-------------------------- USART CR2 Configuration -----------------------*/
  /* Configure the UART Stop Bits: Set STOP[13:12] bits
     according to huart->Init.StopBits value */
  MODIFY_REG(huart->Instance->CR2, USART_CR2_STOP, huart->Init.StopBits);

  /*-------------------------- USART CR1 Configuration -----------------------*/
  /* Configure the UART Word Length, Parity and mode:
     Set the M bits according to huart->Init.WordLength value
     Set PCE and PS bits according to huart->Init.Parity value
     Set TE and RE bits according to huart->Init.Mode value
     Set OVER8 bit according to huart->Init.OverSampling value */

// #if defined(USART_CR1_OVER8)
//   tmpreg = (uint32_t)huart->Init.WordLength | huart->Init.Parity | huart->Init.Mode | huart->Init.OverSampling;
//   MODIFY_REG(huart->Instance->CR1,
//              (uint32_t)(USART_CR1_M | USART_CR1_PCE | USART_CR1_PS | USART_CR1_TE | USART_CR1_RE | USART_CR1_OVER8),
//              tmpreg);
// #else
//   tmpreg = (uint32_t)huart->Init.WordLength | huart->Init.Parity | huart->Init.Mode;
//   MODIFY_REG(huart->Instance->CR1,
//              (uint32_t)(USART_CR1_M | USART_CR1_PCE | USART_CR1_PS | USART_CR1_TE | USART_CR1_RE),
//              tmpreg);
// #endif /* USART_CR1_OVER8 */

//   /*-------------------------- USART CR3 Configuration -----------------------*/
//   /* Configure the UART HFC: Set CTSE and RTSE bits according to huart->Init.HwFlowCtl value */
//   MODIFY_REG(huart->Instance->CR3, (USART_CR3_RTSE | USART_CR3_CTSE), huart->Init.HwFlowCtl);


  // if(huart->Instance == USART1)
  // {
  //   pclk = HAL_RCC_GetPCLK2Freq();
  // }
  // else
  // {
  //   pclk = HAL_RCC_GetPCLK1Freq();
  // }

//   /*-------------------------- USART BRR Configuration ---------------------*/
// #if defined(USART_CR1_OVER8)
//   if (huart->Init.OverSampling == UART_OVERSAMPLING_8)
//   {
//     huart->Instance->BRR = UART_BRR_SAMPLING8(pclk, huart->Init.BaudRate);
//   }
//   else
//   {
//     huart->Instance->BRR = UART_BRR_SAMPLING16(pclk, huart->Init.BaudRate);
//   }
// #else
//   huart->Instance->BRR = UART_BRR_SAMPLING16(pclk, huart->Init.BaudRate);
// #endif /* USART_CR1_OVER8 */
}



void HAL_UART_MspInit(UART_HandleTypeDef *huart) {
    __IO uint32_t tmpreg; 
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
    
    // SET_BIT(RCC->APB2ENR, RCC_APB2ENR_USART1EN);
    /* Delay after an RCC peripheral clock enabling */
    tmpreg = RCC->APB2ENR & RCC_APB2ENR_USART1EN;
    printf("HAL_UART_MspInit %li", tmpreg);
        // UNUSED(tmpreg); 
    // if (huart != NULL) {
    //     stm_uart_init();

    //     inst_num_t inst_num = UART_GET_INST_NUM(huart->Instance);
    //     uart_inst_def_t inst_def = UART_INST_DEF(inst_num);

    //     GPIO_InitTypeDef gpio_init = {0};

    //     // stm_gpio_result_t tx_pin = stm_gpio_get_pin(inst_def.tx_pin);
    //     // stm_gpio_result_t rx_pin = stm_gpio_get_pin(inst_def.rx_pin);
    //     gpio_init.Pin = GPIO_PIN_9;
    //     // gpio_init.Pin = tx_pin.pin_mask;
    //     gpio_init.Mode = GPIO_MODE_AF_PP;
    //     gpio_init.Speed = GPIO_SPEED_FREQ_HIGH;
    //     // HAL_GPIO_Init(tx_pin.port, &gpio_init);
    //     HAL_GPIO_Init(GPIOA, &gpio_init);

    //     gpio_init.Pin = GPIO_PIN_10;
    //     // gpio_init.Pin = rx_pin.pin_mask;
    //     gpio_init.Mode = GPIO_MODE_INPUT;
    //     gpio_init.Pull = GPIO_NOPULL;
    //     // HAL_GPIO_Init(rx_pin.port, &gpio_init);
    //     HAL_GPIO_Init(GPIOA, &gpio_init);
    // }
}



HAL_StatusTypeDef __HAL_UART_Init(UART_HandleTypeDef *huart)
{
  /* Check the UART handle allocation */
  if (huart == NULL)
  {
    return HAL_ERROR;
  }

  /* Check the parameters */
  if (huart->Init.HwFlowCtl != UART_HWCONTROL_NONE)
  {
    /* The hardware flow control is available only for USART1, USART2 and USART3 */
    assert_param(IS_UART_HWFLOW_INSTANCE(huart->Instance));
    assert_param(IS_UART_HARDWARE_FLOW_CONTROL(huart->Init.HwFlowCtl));
  }
  else
  {
    assert_param(IS_UART_INSTANCE(huart->Instance));
  }
  assert_param(IS_UART_WORD_LENGTH(huart->Init.WordLength));
#if defined(USART_CR1_OVER8)
  assert_param(IS_UART_OVERSAMPLING(huart->Init.OverSampling));
#endif /* USART_CR1_OVER8 */

  if (huart->gState == HAL_UART_STATE_RESET)
  {
    /* Allocate lock resource and initialize it */
    huart->Lock = HAL_UNLOCKED;

#if (USE_HAL_UART_REGISTER_CALLBACKS == 1)
    UART_InitCallbacksToDefault(huart);

    if (huart->MspInitCallback == NULL)
    {
      huart->MspInitCallback = HAL_UART_MspInit;
    }

    /* Init the low level hardware */
    huart->MspInitCallback(huart);
#else
    /* Init the low level hardware : GPIO, CLOCK */
    HAL_UART_MspInit(huart);
#endif /* (USE_HAL_UART_REGISTER_CALLBACKS) */
  }

  huart->gState = HAL_UART_STATE_BUSY;

  /* Disable the peripheral */
  __HAL_UART_DISABLE(huart);

  /* Set the UART Communication parameters */
  __UART_SetConfig(huart);

  /* In asynchronous mode, the following bits must be kept cleared:
     - LINEN and CLKEN bits in the USART_CR2 register,
     - SCEN, HDSEL and IREN  bits in the USART_CR3 register.*/
  CLEAR_BIT(huart->Instance->CR2, (USART_CR2_LINEN | USART_CR2_CLKEN));
  CLEAR_BIT(huart->Instance->CR3, (USART_CR3_SCEN | USART_CR3_HDSEL | USART_CR3_IREN));

  /* Enable the peripheral */
  __HAL_UART_ENABLE(huart);

  /* Initialize the UART state */
  huart->ErrorCode = HAL_UART_ERROR_NONE;
  huart->gState = HAL_UART_STATE_READY;
  huart->RxState = HAL_UART_STATE_READY;
  huart->RxEventType = HAL_UART_RXEVENT_TC;

  return HAL_OK;
}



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
    huart1.Instance = USART2; // uart_inst[inst];
    huart1.Init.BaudRate = 115200;
    huart1.Init.WordLength = UART_WORDLENGTH_8B;
    huart1.Init.StopBits = UART_STOPBITS_1;
    huart1.Init.Parity = UART_PARITY_NONE;
    huart1.Init.Mode = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    // huart1.gState = HAL_UART_STATE_RESET;

    if (def_uart == NULL) {
        def_uart = &huart1;
    }
    
    self->impl = &huart1;
    self->inst_num = inst_num;
    self->caps = caps;
    self->stream.impl = &huart1;
    
    if (__HAL_UART_Init(&huart1) != HAL_OK) {
        fatal_error("failed to init uart%i", inst_num);
    }
}






void HAL_UART_MspDeInit(UART_HandleTypeDef* uartHandle) {
    if (uartHandle->Instance==USART1) {
        __HAL_RCC_USART1_CLK_DISABLE();
        HAL_GPIO_DeInit(GPIOA, GPIO_PIN_9|GPIO_PIN_10);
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

