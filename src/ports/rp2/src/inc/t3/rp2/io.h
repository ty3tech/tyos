#pragma once

#include "t3/rp2/core.h"
#include "t3/hal/io.h"


#if OS_CAPS(IO_GPIO)

code_t rp2_gpio_irq_enable(pin_number_t pin_num, irq_flags_tr irq_flags, bool enabled);

#endif
