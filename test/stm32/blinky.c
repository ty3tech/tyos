#include "t3/hal/core.h"
#include "t3/hal/io.h"
#include "t3/time.h"
#include "t3/io/pins.h"
#include "stm32f1xx_hal.h"
#include "t3/stm/gpio.h"

#include <stdio.h>

static io_pin_t b12;

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  // __HAL_RCC_GPIOB_CLK_ENABLE();
  // __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET);

  /*Configure GPIO pin : PB12 */
  GPIO_InitStruct.Pin = GPIO_PIN_12;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

/* USER CODE BEGIN MX_GPIO_Init_2 */
/* USER CODE END MX_GPIO_Init_2 */
}


int main(void)
{
  
  hal_sys_init();

  io_pin_init(&b12, NULL, 27, true);
  hal_io_pin_init(&b12);
  GPIO_PinState state = GPIO_PIN_RESET;

  while (1)
  {
      sleep(100, TIME_PREC_MS);

      io_pin_set_value(&b12, is_on);

      is_on = !is_on;


      // HAL_Delay(500);

      // if (state == GPIO_PIN_SET) {
      //   state = GPIO_PIN_RESET;
      // } else {
      //   state = GPIO_PIN_SET;
      // }

      // HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, state);
  }
}

