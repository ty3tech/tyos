#include "t3/ic/sensors/ultrasonic.h"
#include "t3/core/time.h"


static void __begin_measurement(ultrasonic_sensor_t *self) {
    self->measurement_pending = true;
    self->echo_end = 0;
    self->echo_start = 0;
    self->trigger_start = hal_get_ticks();

    irq_enable(self->irq);

    // Trigger the ultrasonic pulse
    io_pin_set_active(self->trigger, true);
    // TODO: use a timed callback/interrupt? worth it for 10us?
    sleep_us(10);
    io_pin_set_active(self->trigger, false);
}

static void __end_measurement(ultrasonic_sensor_t *self) {
    self->measurement_pending = false;
    irq_disable(self->irq);
}

static void __calculate_distance(ultrasonic_sensor_t *self) {
    ticks_t duration = self->echo_end - self->echo_start;
    time_base_t duration_sec = from_ticks(duration, TIME_PREC_S);
    si_value_t time = SI_VALUE(duration_sec, SI_UNIT_SECOND, SI_FACTOR_BASE);
    // Calculate the distance in centimeters
    si_value_t distance = distance_of_sound(&time, self->dist_factor);
    // float distance = duration * 0.034 / 2;

    // TODO: should we just return the si_value?
    // The pulse duration represents the round-trip time – the time it took for sound 
    // to travel to the object AND back to the sensor. So to get the actual distance, 
    // we need to divide by 2
    double prev = self->last_distance;
    self->last_distance = distance.value / 2;

    if (prev >= 0) {
        self->distance_diff = self->last_distance - prev;
    }
}

static void __echo_irq_handler(event_args_t *eargs) {
    ultrasonic_sensor_t *self = (ultrasonic_sensor_t *)eargs->state;
    if (!self->measurement_pending) {
        warn("echo irq received but no measurement is pending. it may have timed out already? ignoring");
        return;
    }
    gpio_irq_event_args_t *args = eargs->args;
    if (has_any_flags(args->event_mask, IRQ_EVENT_TYPE_EDGE_RISE | IRQ_EVENT_TYPE_HIGH)) {
        if (self->echo_start > 0) {
            warn("echo_start received but echo_start was already set but never received echo_end. ignoring until echo_end received.");
            return;
        }
        self->echo_start = hal_get_ticks();
    } else if (has_any_flags(args->event_mask, IRQ_EVENT_TYPE_EDGE_FALL | IRQ_EVENT_TYPE_LOW)) {
        self->echo_end = hal_get_ticks();
        __end_measurement(self);

        if (self->echo_start > 0) {
            __calculate_distance(self);
            irq_emit_event(&self->on_measure_complete, self, &self->last_distance, NULL);
            if (IRQ_CONTEXT_ACTIVE) {
                try(event_enqueue(&self->on_measure_complete, self, &self->last_distance, NULL, NULL));
            } else {
                event_emit(&self->on_measure_complete, self, &self->last_distance);
            }
        } else {
            error(CODE_INVALID_STATE, "__echo_irq_handler: echo_end received but echo_start never received");
        }

    } else {
        warn("unexpected echo irq event: %i", args->event_mask);
    }
}

code_t ultrasonic_sensor_init(ultrasonic_sensor_t *self, io_pin_t *trigger, io_pin_t *echo, ultrasonic_sensor_config_t *config) {
    validatec(self != NULL && trigger != NULL && echo != NULL, CODE_INVALID_ARGS);

    if (config == NULL) {
        config = &ULTRASONIC_SENSOR_CONFIG();
    }

    self->trigger = io_pin_config_out(trigger, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    self->echo = io_pin_config_in(echo, IO_PIN_FUNC_GPIO, IO_PULL_DOWN, true);

    self->irq = board_get_irq_type(&BOARD_LOCAL, IRQ_TYPE_GPIO, self->echo->pin_nums.gpio);
    validatec(self->irq != NULL, CODE_UNSUPPORTED);
    irq_set_event_types(self->irq, IRQ_EVENT_TYPE_EDGE_CHANGE);

    self->timeout = config->timeout;
    self->dist_factor = config->dist_factor;
    self->time_factor = config->time_factor;

    self->echo_start = 0;
    self->echo_end = 0;
    self->trigger_start = 0;
    self->measurement_pending = false;
    self->last_distance = ULTRASONIC_MEASUREMENT_INVALID;
    self->distance_diff = ULTRASONIC_MEASUREMENT_INVALID;

    event_init(&self->on_measure_complete);

    event_manager_subscribe(&self->irq->events, &IRQ_EVENT_EDGE_CHANGE, __echo_irq_handler, self);
    // irq_enable(self->irq);

    return CODE_SUCCESS;
}

bool ultrasonic_sensor_is_measuring(ultrasonic_sensor_t *self) {
    if (self == NULL) {
        error(CODE_NULL_REF, "ultrasonic_sensor_is_measuring: self is NULL");
        return false;
    };
    return self->measurement_pending;
}

double ultrasonic_sensor_measure(ultrasonic_sensor_t *self) {
    if (self == NULL) {
        error(CODE_NULL_REF, "ultrasonic_sensor_measure: self is NULL");
        return ULTRASONIC_MEASUREMENT_INVALID;
    };

    if (self->measurement_pending) {
        error(CODE_RESOURCE_UNAVAILABLE, "ultrasonic_sensor_measure: a measurement is already pending");
        return ULTRASONIC_MEASUREMENT_INVALID;
    }

    __begin_measurement(self);

    // self->measurement_pending = true;
    // self->echo_end = 0;
    // self->echo_start = 0;
    // self->trigger_start = hal_get_ticks();

    // // Trigger the ultrasonic pulse
    // io_pin_set_active(self->trigger, true);
    // sleep_us(10);
    // io_pin_set_active(self->trigger, false);
    int attempts = 0;
    while (self->echo_end == 0) {
        sleep_us(10);

        if (self->timeout > 0 && hal_get_ticks() - self->trigger_start > self->timeout) {
            error(CODE_TIMEOUT, "ultrasonic_sensor_measure timed out after %lf ms / %d attempts", from_ticks(self->timeout, TIME_PREC_MS), attempts);
            self->last_distance = ULTRASONIC_MEASUREMENT_INVALID;
            // force end the measurement here since we don't know if the irq will
            // trigger or not
            __end_measurement(self);
            break;
        }
        attempts++;
    }

    return self->last_distance;
}

code_t ultrasonic_sensor_measure_async(ultrasonic_sensor_t *self) {
    validatec(self != NULL, CODE_INVALID_ARGS);
    validatecs(!self->measurement_pending, CODE_RESOURCE_UNAVAILABLE, "ultrasonic_sensor_measure_async: a measurement is already pending");

    if (self->on_measure_complete.subscriber_count < 1) {
        warn("ultrasonic_sensor_measure_async: no subscribers for event callback");
    }

    __begin_measurement(self);

    // self->measurement_pending = true;
    // self->echo_end = 0;
    // self->echo_start = 0;
    // self->trigger_start = hal_get_ticks();

    // // Trigger the ultrasonic pulse
    // io_pin_set_active(self->trigger, true);
    // // TODO: use a timed callback/interrupt? worth it for 10us?
    // sleep_us(10);
    // io_pin_set_active(self->trigger, false);

    return CODE_SUCCESS;
}