#include "stm32f7xx_hal.h"
#include "t3/stm/gpio.h"
#include "t3/stm/board.h"
#include "t3/io/pins.h"


bool __gpio_initialized = false;

pin_number_t stm_gpio_get_pin_index(uint8_t port_start, pin_number_t pin_num) {
  return (pin_num - port_start);
}

pin_number_t stm_gpio_get_pin_mask(uint8_t port_start, pin_number_t pin_num) {
  return (pin_number_t)pow(2, stm_gpio_get_pin_index(port_start, pin_num));
}

stm_gpio_result_t stm_gpio_get_port(pin_number_t pin_num) {
  if (pin_num < GPIOB_PIN_START) {
    return (stm_gpio_result_t){ .port = GPIOA, .pin_num = stm_gpio_get_pin_mask(0, pin_num) };
  }
  else if (pin_num < GPIOC_PIN_START) {
    return (stm_gpio_result_t){ .port = GPIOB, .pin_num = stm_gpio_get_pin_mask(GPIOB_PIN_START, pin_num) };
  }
  else if (pin_num < GPIOD_PIN_START) {
    return (stm_gpio_result_t){ .port = GPIOC, .pin_num = stm_gpio_get_pin_mask(GPIOC_PIN_START, pin_num) };
  }
  else if (pin_num < GPIOH_PIN_START) {
    return (stm_gpio_result_t){ .port = GPIOD, .pin_num = stm_gpio_get_pin_mask(GPIOD_PIN_START, pin_num) };
  }
  else if (pin_num < PINS_TOTAL) {
    return (stm_gpio_result_t){ .port = GPIOH, .pin_num = stm_gpio_get_pin_mask(GPIOH_PIN_START, pin_num) };
  } else {
    raise_error_msgf("invalid gpio pin: %i", pin_num);
  }

  return (stm_gpio_result_t){0};
}


void hal_io_pin_init(pin_number_t pin_num) {
  if (!__gpio_initialized) {
    stm_init_gpio();
  }

  stm_gpio_result_t result = stm_gpio_get_port(pin_num); 

  // is reset necessary? maybe only if it's already active?
  HAL_GPIO_WritePin(result.port, result.pin_num, GPIO_PIN_RESET);

  GPIO_InitTypeDef GPIO_InitStruct = { 0 };
  GPIO_InitStruct.Pin = result.pin_num;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(result.port, &GPIO_InitStruct);
}

// TODO: need to make pin config and changes more verbose, able to set all config at once
// or dedicated functions for set_[mode]
void hal_io_pin_set_dir(pin_number_t pin_num, io_dir_t dir) {
  stm_gpio_result_t result = stm_gpio_get_port(pin_num); 
  GPIO_InitTypeDef init = { 0 };
  init.Pin = result.pin_num;
  if (dir == IO_DIR_OUT) {
    init.Mode = GPIO_MODE_OUTPUT_PP;
  } else if (dir == IO_DIR_IN) {
    init.Mode = GPIO_MODE_INPUT;
  } else {
    init.Mode = GPIO_MODE_ANALOG; //?
  }
  init.Pull = GPIO_NOPULL;
  init.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(result.port, &init);
}

void hal_io_pin_write(pin_number_t pin_num, bool value) {
  stm_gpio_result_t result = stm_gpio_get_port(pin_num); 
  HAL_GPIO_WritePin(result.port, result.pin_num, value ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

bool hal_io_pin_read(pin_number_t pin_num) {
  stm_gpio_result_t result = stm_gpio_get_port(pin_num); 
  return HAL_GPIO_ReadPin(result.port, result.pin_num) == GPIO_PIN_SET;
}

// extern void hal_io_pin_config(pin_number_t pin_num, io_dir_t dir, io_pull_t pull, bool value);
void hal_io_pin_set_pull(pin_number_t pin_num, io_pull_t pull) {
  stm_gpio_result_t result = stm_gpio_get_port(pin_num); 
  GPIO_InitTypeDef init = { 0 };
  init.Pin = result.pin_num;
  if (pull == IO_PULL_UP) {
    init.Mode = GPIO_MODE_OUTPUT_PP;
    init.Pull = GPIO_PULLUP;
  } else if (pull == IO_PULL_DOWN) {
    init.Mode = GPIO_MODE_OUTPUT_PP;
    init.Pull = GPIO_PULLDOWN;
  } else {
    init.Mode = GPIO_MODE_OUTPUT_OD;
    init.Pull = GPIO_NOPULL; //?
  }
  init.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(result.port, &init);
}

extern void hal_io_pin_deinit(pin_number_t pin_num) {
  stm_gpio_result_t result = stm_gpio_get_port(pin_num); 
  HAL_GPIO_DeInit(result.port, result.pin_num);
}


/** Configure pins as
        * Analog
        * Input
        * Output
        * EVENT_OUT
        * EXTI
*/
void stm_init_gpio()
{
  // GPIO_InitTypeDef GPIO_InitStruct = { 0 };

  /* GPIO Ports Clock Enable */
  if (!__gpio_initialized) {
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOH_CLK_ENABLE();

    __gpio_initialized = true;
  }

  // /*Configure GPIO pin Output Level */
  // HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15 | GPIO_PIN_2
  //   | GPIO_PIN_3, GPIO_PIN_RESET);

  // /*Configure GPIO pin Output Level */
  // HAL_GPIO_WritePin(GPIOH, GPIO_PIN_0 | GPIO_PIN_1, GPIO_PIN_RESET);

  // /*Configure GPIO pin Output Level */
  // HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_RESET);

  // /*Configure GPIO pins : PC13 PC14 PC15 PC2
  //                          PC3 */
  // GPIO_InitStruct.Pin = GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15 | GPIO_PIN_2
  //   | GPIO_PIN_3;
  // GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  // GPIO_InitStruct.Pull = GPIO_NOPULL;
  // GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  // HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  // /*Configure GPIO pins : PH0 PH1 */
  // GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1;
  // GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  // GPIO_InitStruct.Pull = GPIO_NOPULL;
  // GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  // HAL_GPIO_Init(GPIOH, &GPIO_InitStruct);

  // /*Configure GPIO pin : PA6 */
  // GPIO_InitStruct.Pin = GPIO_PIN_6;
  // GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  // GPIO_InitStruct.Pull = GPIO_NOPULL;
  // GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  // HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  // /*Configure GPIO pins : PA9 PA10 PA11 PA12 */
  // GPIO_InitStruct.Pin = GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_12;
  // GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  // GPIO_InitStruct.Pull = GPIO_NOPULL;
  // HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

}

/* USER CODE BEGIN 2 */

/* USER CODE END 2 */
