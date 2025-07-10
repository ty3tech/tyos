#pragma once

#include "t3/rp2/core.h"
#include "t3/hal/io.h"
#include "t3/io/irq.h"


#if OS_CAPS(IO_GPIO)

code_t rp2_gpio_irq_enable(pin_number_t pin_num, irq_event_type_t event_types, bool enabled);

#endif
