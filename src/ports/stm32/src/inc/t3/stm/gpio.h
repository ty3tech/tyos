#ifndef __GPIO_H__
#define __GPIO_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "t3/stm/core.h"
#include "t3/io/pins.h"


typedef uint16_t stm_pin_mask_t;

typedef struct {
  GPIO_TypeDef *port;
  pin_number_t pin_num;
  stm_pin_mask_t pin_mask;
} stm_gpio_result_t;


void stm_gpio_init();
stm_gpio_result_t stm_gpio_get_pin(pin_number_t pin_num);
pin_number_t stm_gpio_get_pin_index(uint8_t port_start, pin_number_t pin_num);
stm_pin_mask_t stm_gpio_get_pin_mask(uint8_t port_start, pin_number_t pin_num);
// stm_gpio_result_t stm_gpio_get_port(pin_number_t pin_num);



#ifdef __cplusplus
}
#endif
#endif /*__ GPIO_H__ */

