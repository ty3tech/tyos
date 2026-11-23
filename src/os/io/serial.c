#include "t3/io/serial.h"


code_t serial_config_set_mode(serial_config_t *config, serial_mode_t mode) {
    validate_not_null(config);

    switch (mode) {
        case SERIAL_MODE_0:
            config->polarity = SERIAL_POLARITY_0;
            config->phase = SERIAL_PHASE_0;
            break;
        case SERIAL_MODE_1:
            config->polarity = SERIAL_POLARITY_0;
            config->phase = SERIAL_PHASE_1;
            break;
        case SERIAL_MODE_2:
            config->polarity = SERIAL_POLARITY_1;
            config->phase = SERIAL_PHASE_0;
            break;
        case SERIAL_MODE_3:
            config->polarity = SERIAL_POLARITY_1;
            config->phase = SERIAL_PHASE_1;
            break;
        default:
            return error(CODE_INVALID_STATE, "Unknown or unsupported serial mode: %d", mode);
    }
    return CODE_SUCCESS;
}

serial_mode_t serial_config_get_mode(serial_config_t *config) {
    validate_not_null(config);

    if (config->polarity == SERIAL_POLARITY_0 && config->phase == SERIAL_PHASE_0) {
        return SERIAL_MODE_0;
    } else if (config->polarity == SERIAL_POLARITY_0 && config->phase == SERIAL_PHASE_1) {
        return SERIAL_MODE_1;
    } else if (config->polarity == SERIAL_POLARITY_1 && config->phase == SERIAL_PHASE_0) {
        return SERIAL_MODE_2;
    } else if (config->polarity == SERIAL_POLARITY_1 && config->phase == SERIAL_PHASE_1) {
        return SERIAL_MODE_3;
    } else {
        error(CODE_INVALID_STATE, "Unknown or unsupported serial mode, CPOL=%d, CPHA=%d", config->polarity, config->phase);
        return SERIAL_MODE_UNKNOWN;
    }
}