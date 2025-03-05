#pragma once


#include "t3/core.h"
#include "t3/hal/io.h"
#include "t3/io/pins.h"
#include "t3/hal/claims.h"



#if OS_CAPS(IO_GPIO)

code_t gpio_ctrl_init(gpio_ctrl_t *self, inst_num_t pin_cnt, io_pin_t *pins);
code_t gpio_ctrl_deinit(gpio_ctrl_t *self);
io_pin_t *gpio_ctrl_claim_pin(gpio_ctrl_t *self, inst_num_t pin_num, pin_num_scheme_t scheme);
bool gpio_ctrl_release_pin(gpio_ctrl_t *self, io_pin_t *pin);
io_pin_t *gpio_ctrl_get_pin(gpio_ctrl_t *self, inst_num_t pin_num, pin_num_scheme_t scheme);
bool gpio_ctrl_try_claim_pin(gpio_ctrl_t *self, inst_num_t pin_num, pin_num_scheme_t scheme, io_pin_t **pin_out);

#endif
