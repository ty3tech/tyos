#pragma once


#include "t3/hal/serial.h"


// code_t serial_interface_

code_t serial_config_set_mode(serial_config_t *config, serial_mode_t mode);
serial_mode_t serial_config_get_mode(serial_config_t *config);