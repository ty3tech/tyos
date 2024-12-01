#pragma once

#include "t3/core.h"
#include "t3/io/pins.h"
#include "t3/core/events.h"


#if OS_CAPS(IO_SENSORS)


typedef struct {
    io_pin_t *trigger_pin;
    bool use_irq;
    ticks_t deactivate_delay;
    ticks_t activate_delay;
} sensor_config_t;

typedef struct {
    ticks_t activated_ticks;
} sensor_state_t;

typedef struct __sensor {
    bool(*is_active)(struct __sensor *self);
#if OS_CAPS(CORE_EVENTS)
    event_t on_activated;
    event_t on_deactivated;
#endif
    sensor_config_t config;
    sensor_state_t state;
} sensor_t;



void sensor_init(sensor_t *self, sensor_config_t config);
void sensor_update(sensor_t *self);

#endif