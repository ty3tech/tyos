#include "t3/stm/gpio.h"
#include "t3/stm/board.h"
#include "t3/io/pins.h"


void stm_gpio_init() {
    /* GPIO Ports Clock Enable */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
}

unsigned short powu16(unsigned short base, unsigned short exp) {
    unsigned short result = 1;
    for (;;)
    {
        if (exp & 1)
            result *= base;
        exp >>= 1;
        if (!exp)
            break;
        base *= base;
    }

    return result;
}

unsigned int powu32(unsigned int a, unsigned int b) {
    unsigned int result = 1;

    if (b > 0) {
      for (unsigned int i = 0; i < b; i++) {
          result *= a;
      }
    }

    return result;
}

stm_gpio_result_t stm_gpio_get_pin(pin_number_t pin_num) {
    uint8_t start = 0;
    GPIO_TypeDef *port = NULL;
    
    for (uint8_t i = 0; i < GPIO_PORT_COUNT; i++) {
        if (pin_num < (start + GPIO_PORT_PINS(i))) {
            port = GPIO_PORT(i);
            break;
        } else {
            start += GPIO_PORT_PINS(i);
        }
    }

    if (port == NULL) {
        if (pin_num < start) {
            port = GPIO_PORT(GPIO_PORT_COUNT - 1);
            start -= GPIO_PORT_PINS(GPIO_PORT_COUNT - 1);
        } else {
            // fatal_error("invalid pin_num: %i", pin_num);
            return (stm_gpio_result_t){0};
        }
    }

    return (stm_gpio_result_t){ 
        .port = port, 
        .pin_num = stm_gpio_get_pin_index(start, pin_num),
        .pin_mask = stm_gpio_get_pin_mask(start, pin_num),
    };
}

pin_number_t stm_gpio_get_pin_index(uint8_t port_start, pin_number_t pin_num) {
  return (pin_num - port_start);
}

stm_pin_mask_t stm_gpio_get_pin_mask(uint8_t port_start, pin_number_t pin_num) {
  pin_number_t index = stm_gpio_get_pin_index(port_start, pin_num);
  stm_pin_mask_t mask = 1 << index;
  return mask;
}

void hal_io_pin_init(io_pin_t *self) {
    stm_gpio_result_t result = stm_gpio_get_pin(self->pin_num); 

    // is reset necessary? maybe only if it's already active?
    // HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET);
    // HAL_GPIO_WritePin(result.port, result.pin_mask, GPIO_PIN_RESET);

    GPIO_InitTypeDef GPIO_InitStruct = { 0 };
    // GPIO_InitStruct.Pin = GPIO_PIN_12;
    GPIO_InitStruct.Pin = result.pin_mask;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    HAL_GPIO_Init(result.port, &GPIO_InitStruct);
    // HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

// TODO: need to make pin config and changes more verbose, able to set all config at once
// or dedicated functions for set_[mode]
void hal_io_pin_set_dir(pin_number_t pin_num, io_dir_t dir) {
  stm_gpio_result_t result = stm_gpio_get_pin(pin_num); 
  GPIO_InitTypeDef init = { 0 };
  init.Pin = result.pin_mask;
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
  stm_gpio_result_t result = stm_gpio_get_pin(pin_num); 
  HAL_GPIO_WritePin(result.port, result.pin_mask, value ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

bool hal_io_pin_read(pin_number_t pin_num) {
  stm_gpio_result_t result = stm_gpio_get_pin(pin_num); 
  return HAL_GPIO_ReadPin(result.port, result.pin_mask) == GPIO_PIN_SET;
}

// extern void hal_io_pin_config(pin_number_t pin_num, io_dir_t dir, io_pull_t pull, bool value);
void hal_io_pin_set_pull(pin_number_t pin_num, io_pull_t pull) {
  stm_gpio_result_t result = stm_gpio_get_pin(pin_num); 
  GPIO_InitTypeDef init = { 0 };
  init.Pin = result.pin_mask;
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
  stm_gpio_result_t result = stm_gpio_get_pin(pin_num); 
  HAL_GPIO_DeInit(result.port, result.pin_mask);
}
