#include "config.h"
#include "t3/esp32/core.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gptimer.h"
#include "esp_timer.h"

#include "t3/core/mem.h"
#include "t3/core/time.h"
#include "t3/hal/sys.h"
#include "rom/ets_sys.h"


#ifndef HAL_TICKS_PER_SEC
#define HAL_TICKS_PER_SEC (configTICK_RATE_HZ)
#endif


typedef struct {
    esp_timer_handle_t timer;
    async_alarm_t *alarm;
} t3_esp32_async_alarm_t;

static void __async_alarm_callback(void *arg) {
    t3_esp32_async_alarm_t *alarm_impl = (t3_esp32_async_alarm_t *)arg;
    ticks_t resched = alarm_impl->alarm->callback(alarm_impl->alarm);
    if (resched > 0) {
        esp_timer_start_once(alarm_impl->timer, from_ticks(resched, TIME_PREC_US));
    }
}


// static TickType_t __last_sleep_wakeup;


void hal_time_init() {
    // TODO: clock setup?
    // portTICK_PERIOD_MS
    // configTICK_RATE_HZ
}

ticks_t hal_get_ticks() {
    return (ticks_t)xTaskGetTickCount();
}

void hal_sleep(ticks_t ticks) {
    // TickType_t ms = pdMS_TO_TICKS(time_convert(ticks, TIME_PREC_TICKS, TIME_PREC_MS));
    // portTICK_PERIOD_MS
    // __last_sleep_wakeup = xTaskGetTickCount();
    vTaskDelay(ticks);
    // hal_try(xTaskDelayUntil(&__last_sleep_wakeup, ms));
}

void hal_wait_ticks(ticks_t us) {
    // TODO: this should not do the same as sleep, should calculate the time to wait
    // based on frame time and the number of us to wait without going into a sleep state
    ets_delay_us(us);
    // hal_sleep(us);
}


void hal_async_alarm_init(async_alarm_t *alarm) {
    esp_timer_handle_t timer;
    t3_esp32_async_alarm_t *alarm_impl = mem->alloc(sizeof(t3_esp32_async_alarm_t));
    alarm_impl->alarm = alarm;
    alarm_impl->timer = timer;
    const esp_timer_create_args_t config = {
        .callback = __async_alarm_callback,
        .arg = &alarm_impl,
        .name = "async_alarm",
    };
    esp_timer_create(&config, &timer);

    // gptimer_handle_t timer = NULL;
    // gptimer_config_t config = {
    //     .clk_src = GPTIMER_CLK_SRC_DEFAULT,
    //     .direction = GPTIMER_COUNT_UP,
    //     .resolution_hz = TIME_PREC_US
    // };
    // ESP_ERROR_CHECK(gptimer_new_timer(&config, &timer));

    alarm->impl = alarm_impl;
}

code_t hal_async_alarm_set(struct __async_alarm *alarm, ticks_t delay) {
    t3_esp32_async_alarm_t *alarm_impl = (t3_esp32_async_alarm_t *)alarm->impl;
    try_raise(esp_timer_start_once(alarm_impl->timer, from_ticks(delay,  TIME_PREC_US)));
    return _os_code;
}

void hal_async_alarm_cancel(struct __async_alarm *alarm) {
    t3_esp32_async_alarm_t *alarm_impl = (t3_esp32_async_alarm_t *)alarm->impl;
    try_raise(esp_timer_stop(alarm_impl->timer));
}

void hal_async_alarm_dispose(struct __async_alarm *alarm) {
    t3_esp32_async_alarm_t *alarm_impl = (t3_esp32_async_alarm_t *)alarm->impl;
    if (esp_timer_is_active(alarm_impl->timer)) {
        hal_async_alarm_cancel(alarm);
    }
    try_raise(esp_timer_delete(alarm_impl->timer));
    mem->free(alarm_impl);
    alarm->impl = NULL;
}
