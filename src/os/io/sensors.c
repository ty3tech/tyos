#include "t3/io/sensors.h"
#include "t3/sys/kernel.h"
#include "t3/core/log.h"


#if OS_CAPS(IO_SENSORS)


static bool __is_active(sensor_t *self) {
    if (self->config.trigger_pin != NULL) {
        return self->config.trigger_pin->is_active.get(self->config.trigger_pin);
    } else {
        error(CODE_UNIMPLEMENTED, "non-pin sensors not implemented");
        return false;
    }
}

static void __reset_state(sensor_state_t *state) {
    state->activated_ticks = 0;
}

// static void __reset_config(sensor_config_t *config) {
//     config->trigger_pin = NULL;
//     config->use_irq = false;
//     config->deactivate_delay = 0;
//     config->activate_delay = 0;
// }

static void __reset_sensor(sensor_t *self) {
    __reset_state(&self->state);
    self->is_active = NULL;
    event_init(&self->on_activated);
    event_init(&self->on_deactivated);
}


void sensor_init(sensor_t *self, sensor_config_t config) {
    __reset_sensor(self);
    self->config = config;
    self->is_active = &__is_active;

    if (self->config.use_irq) {

    }
}

void sensor_update(sensor_t *self) {
    if (self->state.activated_ticks > 0 
        && !__is_active(self)
        && (self->state.activated_ticks - sys.clk.ticks) > self->config.deactivate_delay) {
        self->state.activated_ticks = 0;
        event_emit(&self->on_deactivated, self, NULL);
    } else if (self->state.activated_ticks == 0 && __is_active(self)) {
        self->state.activated_ticks = sys.clk.ticks;
        event_emit(&self->on_activated, self, NULL);
    }
}

#endif