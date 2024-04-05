#ifndef __GPIO_H__
#define __GPIO_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "t3/stm/core.h"
#include "t3/io/pins.h"


#define PINS_PER_PORT 16
#define GPIOA_PIN_START 0
#define GPIOB_PIN_START PINS_PER_PORT
#define GPIOC_PIN_START (PINS_PER_PORT * 2)
#define GPIOD_PIN_START (PINS_PER_PORT * 3)
#define GPIOH_PIN_START (GPIOD_PIN_START + 2)
#define PINS_TOTAL GPIOH_PIN_START + 2


typedef struct {
  GPIO_TypeDef *port;
  uint16_t pin_mask;
  uint8_t pin_count;
  io_pin_t *pins;
} stm_gpio_port_t;


typedef struct {
  GPIO_TypeDef *port;
  uint8_t pin_num;
} stm_gpio_result_t;

void hal_io_pin_init(pin_number_t pin_num);

void stm_init_gpio();
pin_number_t stm_gpio_get_pin_index(uint8_t port_start, pin_number_t pin_num);
pin_number_t stm_gpio_get_pin_mask(uint8_t port_start, pin_number_t pin_num);
stm_gpio_result_t stm_gpio_get_port(pin_number_t pin_num);



#ifdef __cplusplus
}
#endif
#endif /*__ GPIO_H__ */

