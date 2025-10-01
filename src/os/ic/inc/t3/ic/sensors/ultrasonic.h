#pragma once


#include "t3/core.h"
#include "t3/io/pins.h"
#include "t3/io/board.h"
#include "t3/io/irq.h"
#include "t3/convert.h"


#define ULTRASONIC_MEASUREMENT_INVALID -1.0f


typedef struct {
    io_pin_t *trigger;
    io_pin_t *echo;
    irq_t *irq;
    ticks_t trigger_start;
    ticks_t echo_start;
    ticks_t echo_end;
    double last_distance;
    double distance_diff;
    bool measurement_pending;
    ticks_t timeout;
    si_factor_t dist_factor;
    si_factor_t time_factor;
    event_t on_measure_complete;
} ultrasonic_sensor_t;

typedef struct {
    ticks_t timeout;
    si_factor_t dist_factor;
    si_factor_t time_factor;
} ultrasonic_sensor_config_t;
#define ULTRASONIC_SENSOR_CONFIG_DEFAULT \
    .timeout = TICKS_PER_SEC, \
    .dist_factor = SI_FACTOR_CENTI, \
    .time_factor = SI_FACTOR_BASE
#define ULTRASONIC_SENSOR_CONFIG(...) CONFIG(ultrasonic_sensor_config_t, ULTRASONIC_SENSOR_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))


code_t ultrasonic_sensor_init(ultrasonic_sensor_t *sensor, io_pin_t *trigger, io_pin_t *echo, ultrasonic_sensor_config_t *config);
double ultrasonic_sensor_measure(ultrasonic_sensor_t *sensor);
code_t ultrasonic_sensor_measure_async(ultrasonic_sensor_t *sensor);
bool ultrasonic_sensor_is_measuring(ultrasonic_sensor_t *self);

