#include "t3/ic/displays/st77x.h"
#include "t3/io/spi.h"


#if OS_CAPS(IC_DISPLAYS_ST77x)

code_t st77x_spi_config(display_driver_t *driver, serial_config_t *config) {
    validate(config != NULL);
    // the controller's maximum. a display on wiring that can't take it sets a lower
    // rate in display_config_t.bus_params.baudrate.
    config->baudrate = driver->max_speed_hz;
    config->byteorder = BYTE_ORDER_MSB;
    return serial_config_set_mode(config, SERIAL_MODE_0);
}

code_t st77x_spi3_config(display_driver_t *driver, serial_config_t *config) {
    try_fail(st77x_spi_config(driver, config));
    // +1 bit for D/C before each byte
    config->data_bits = SERIAL_DATABITS_9;
    return CODE_SUCCESS;
}

code_t st77x_spi4_config(display_driver_t *driver, serial_config_t *config) {
    try_fail(st77x_spi_config(driver, config));
    config->data_bits = SERIAL_DATABITS_8;
    return CODE_SUCCESS;
}

#endif