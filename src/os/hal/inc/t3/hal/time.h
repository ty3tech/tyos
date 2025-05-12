#pragma once

#include "t3/hal/core.h"
#include "t3/time.h"



#if HAL_CAPS(TIME)

#ifndef HAL_TICKS_PER_SEC
#define HAL_TICKS_PER_SEC 1000000
#endif

extern code_t hal_time_init();

extern ticks_t hal_get_ticks();
extern void hal_sleep_sec(time_base_t seconds);
extern void hal_sleep_ms(uint32_t ms);
extern void hal_sleep_us(uint64_t us);
extern void hal_sleep_ticks(ticks_t ticks);
extern void hal_sleep_until(time_measure_t measurement, ticks_t ticks);
extern void hal_wait_ticks(ticks_t ticks);

extern void hal_async_alarm_init(struct __async_alarm *alarm);
extern code_t hal_async_alarm_set(struct __async_alarm *alarm, ticks_t start, time_measure_t time_measure);
extern void hal_async_alarm_cancel(struct __async_alarm *alarm);
extern void hal_async_alarm_dispose(struct __async_alarm *alarm);

#endif