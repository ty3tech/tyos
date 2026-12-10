#pragma once

#include "t3/core.h"
#include "t3/ic/displays/display.h"
#include "t3/gui/canvas.h"
#include "t3/io/spi.h"
#include "t3/io/pwm.h"


#if OS_CAPS(IC_DISPLAYS_ST77x)

code_t st77x_spi_config(display_driver_t *driver, serial_config_t *config);
code_t st77x_spi3_config(display_driver_t *driver, serial_config_t *config);
code_t st77x_spi4_config(display_driver_t *driver, serial_config_t *config);

#endif