#include "t3/esp32/core.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gptimer.h"

#include "t3/hal/time.h"
#include "t3/hal/sys.h"


#ifndef HAL_TICKS_PER_SEC
#define HAL_TICKS_PER_SEC (configTICK_RATE_HZ)
#endif


static TickType_t __last_sleep_wakeup;


void hal_time_init() {
    // TODO: clock setup?
}

ticks_t hal_get_ticks() {
    return (ticks_t)xTaskGetTickCount();
}

void hal_sleep(ticks_t ticks) {
    code_t result = hal_sys_translate_result_code(xTaskDelayUntil(&__last_sleep_wakeup, ticks));
}

void hal_wait_ticks(ticks_t us) {
    // TODO: this should not do the same as sleep, should calculate the time to wait
    // based on frame time and the number of us to wait without going into a sleep state
    hal_sleep(us);
}


void hal_async_alarm_init(struct __async_alarm *alarm) {
    gptimer_handle_t timer = NULL;
    gptimer_config_t config = {
        .clk_src = GPTIMER_CLK_SRC_DEFAULT,
        .direction = GPTIMER_COUNT_UP,
        .resolution_hz = TIME_PREC_US
    };
    ESP_ERROR_CHECK(gptimer_new_timer(&config, &timer));

}

code_t hal_async_alarm_set(struct __async_alarm *alarm, ticks_t delay);
void hal_async_alarm_cancel(struct __async_alarm *alarm);
void hal_async_alarm_dispose(struct __async_alarm *alarm);
