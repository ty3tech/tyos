#include "t3/ic/sensors/ldr.h"


code_t ldr_init_series(ldr_t *self, ldr_series_t series, input_adc_t *in_adc, ldr_config_t *config) {
    validatec(self != NULL && in_adc != NULL, CODE_NULL_REF);
    validatec(series != LDR_SERIES_UNKNOWN, CODE_INVALID_PARAM);

    if (config == NULL) {
        config = &LDR_CONFIG();
    }
    
    si_range_t ldo_resistance = SI_RANGE_INVALID;

    switch (series) {
        case LDR_SERIES_5516:
            ldo_resistance = SI_RANGE(5000.0, 10000.0, SI_UNIT_OHM, SI_FACTOR_BASE); // 10k ohm
            config->max_power = SI_VALUE(90.0f, SI_UNIT_WATT, SI_FACTOR_MILLI); // 90mW
            config->dark_resistance = SI_VALUE(0.5f, SI_UNIT_OHM, SI_FACTOR_MEGA); // .5M ohm
            break;
        case LDR_SERIES_5528:
            ldo_resistance = SI_RANGE(10000.0, 20000.0, SI_UNIT_OHM, SI_FACTOR_BASE); // 2.2k ohm
            config->max_power = SI_VALUE(100.0f, SI_UNIT_WATT, SI_FACTOR_MILLI); // 100mW
            config->dark_resistance = SI_VALUE(1.0f, SI_UNIT_OHM, SI_FACTOR_MEGA); // 1M ohm
            break;
        default:
            return error(CODE_INVALID_PARAM, "ldr_init_series: unknown series");
    }

    return ldr_init(self, ldo_resistance, in_adc, config);
}

code_t ldr_init(ldr_t *self, si_range_t ldo_resistance, input_adc_t *in_adc, ldr_config_t *config) {
    validatec(self != NULL && in_adc != NULL, CODE_INVALID_ARGS);

    if (config == NULL) {
        config = &LDR_CONFIG();
    }

    self->in_adc = in_adc;
    self->ldo_resistance = si_range_convert(&ldo_resistance, SI_FACTOR_BASE);
    self->last_value = SI_VALUE(0, SI_UNIT_VOLT, self->out_factor);
    self->value_diff = SI_VALUE(0, SI_UNIT_VOLT, self->out_factor);

    self->out_pin = config->out_pin;
    self->out_factor = config->out_factor;
    self->voltage_div_resistance = si_value_convert(&config->voltage_div_resistance, SI_FACTOR_BASE);
    self->output_voltage = si_value_convert(&config->output_voltage, SI_FACTOR_BASE);
    self->dark_resistance = si_value_convert(&config->dark_resistance, SI_FACTOR_BASE);
    self->max_power = si_value_convert(&config->max_power, SI_FACTOR_BASE);

    if (!SI_VALUE_IS_VALID(&self->output_voltage)) {
        if (self->out_pin != NULL) {
            self->output_voltage = SI_VALUE(self->out_pin->gpio->vref, SI_UNIT_VOLT, SI_FACTOR_BASE);
        } else {
            self->output_voltage = SI_VALUE(BOARD_GPIO_VREF, SI_UNIT_VOLT, SI_FACTOR_BASE);
        }
    }

    if (self->out_pin != NULL) {
        io_pin_config_out(self->out_pin, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    }

#if OS_CAPS(CORE_EVENTS)
    try_fail(event_manager_init(&self->events, &EVENT_MANAGER_CONFIG(.event_id_type = HASHTABLE_KEY_STR)));
#endif

    return CODE_SUCCESS;
}

// R1 = LDR == light dependent resistor
// R2 = VDR == voltage divider resistor
// Vout = (V1 * R2) / (R1 + R2)
// Vout = (V1 * VDR) / (LDR + VDR)
static float __calc_voltage(float v1, float r1, float r2) {
    return (v1 * r2) / (r1 + r2);
}

si_value_t ldr_read(ldr_t *self) {
    if (self->out_pin != NULL) {
        io_pin_set_active(self->out_pin, true);
    }
    float adc_value = input_adc_get_value(self->in_adc);
    if (self->out_pin != NULL) {
        io_pin_set_active(self->out_pin, false);
    }
    return SI_VALUE(adc_value, SI_UNIT_VOLT, self->out_factor);
}

float ldr_get_value(ldr_t *self) {
    if (self == NULL) {
        error(CODE_NULL_REF, "ldr_get_value: ldr instance is NULL");
        return -1.0f;
    }

    if (self->out_pin != NULL) {
        io_pin_set_active(self->out_pin, true);
    }
    float adc_volts = input_adc_get_value(self->in_adc);
    if (self->out_pin != NULL) {
        io_pin_set_active(self->out_pin, false);
    }

    float result_pct = 0.0f;
    float v1_volts = si_value_convert(&self->output_voltage, SI_FACTOR_BASE).value;
    float ldr_min_ohms = si_value_convert(&self->ldo_resistance.min, SI_FACTOR_BASE).value;
    float ldr_max_ohms = si_value_convert(&self->ldo_resistance.max, SI_FACTOR_BASE).value;

    if (SI_VALUE_IS_VALID(&self->voltage_div_resistance)) {
        float vdr_ohms = si_value_convert(&self->voltage_div_resistance, SI_FACTOR_BASE).value;

        // Read the ADC value and convert it to a voltage
        float max_value = __calc_voltage(v1_volts, ldr_max_ohms, vdr_ohms);
        float min_value = __calc_voltage(v1_volts, ldr_min_ohms, vdr_ohms);

        result_pct = (adc_volts - min_value) / (max_value - min_value);
    } else {
        // TODO: not sure how or if we should handle this case
        warn("ldr_get_value: no voltage divider resistor specified, assuming LDR is connected directly to Vout");
        // no voltage divider resistor, so we assume the LDR is connected directly to Vout
        // float max_value = v1_volts; // when LDR is 0 ohms
        // float min_value = __calc_voltage(v1_volts, ldr_ohms, 0.1f); // when LDR is very high resistance

        // result_pct = (adc_volts - min_value) / (max_value - min_value);

        result_pct = adc_volts / v1_volts;
    }
    
    return result_pct;
}