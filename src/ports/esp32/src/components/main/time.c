#include "t3/esp32/core.h"
#include "t3/core/time.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gptimer.h"
#include "esp_timer.h"
#include "esp_freertos_hooks.h"

#include "t3/core/mem.h"
#include "t3/core/time.h"
#include "t3/hal/sys.h"
#include "rom/ets_sys.h"


#if OS_CAPS(CORE_TIME)

#ifndef HAL_TICKS_PER_SEC
#define HAL_TICKS_PER_SEC (configTICK_RATE_HZ)
#endif


typedef struct {
    esp_timer_handle_t timer;
    async_alarm_t *alarm;
} t3_esp32_async_alarm_t;

static void __async_alarm_callback(void *arg) {
    t3_esp32_async_alarm_t *alarm_impl = (t3_esp32_async_alarm_t *)arg;
    int64_t resched = alarm_impl->alarm->callback(alarm_impl->alarm);
    ticks_t prev_run = alarm_impl->alarm->next_run_abs;

    // return < 0 to reschedule the same alarm this many ticks from the time the alarm was previously scheduled to fire
    // return > 0 to reschedule the same alarm this many ticks from the time this method returns
    // return 0 to not reschedule the alarm
    if (resched > 0) {
        hal_try(esp_timer_start_once(alarm_impl->timer, from_ticks(resched, TIME_PREC_US)));
        alarm_impl->alarm->next_run_abs = resched;
    } else if (resched < 0) {
        ticks_t next_run_abs = alarm_impl->alarm->next_run_abs + resched;
        ticks_t now = hal_get_ticks();
        ticks_t next_run;
        if (next_run_abs < now) {
            next_run = 0;
            next_run_abs = now;
        } else {
            next_run = next_run - now;
        }
        hal_try(esp_timer_start_once(alarm_impl->timer, from_ticks(next_run, TIME_PREC_US)));
        alarm_impl->alarm->next_run_abs = next_run_abs;
    } else {
        async_alarm_dispose(alarm_impl->alarm);
    }
}


// static TickType_t __last_sleep_wakeup;


code_t hal_time_init() {
    // TODO: clock setup?
    // portTICK_PERIOD_MS
    // configTICK_RATE_HZ
    return CODE_SUCCESS;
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

code_t hal_async_alarm_set(struct __async_alarm *alarm, ticks_t start, time_measure_t time_measure) {
    t3_esp32_async_alarm_t *alarm_impl = (t3_esp32_async_alarm_t *)alarm->impl;
    if (time_measure == TIME_MEASURE_ABSOLUTE) {
        // esp_timer expects relative time
        start = start - hal_get_ticks();
    } 
    try_raise(esp_timer_start_once(alarm_impl->timer, from_ticks(start,  TIME_PREC_US)));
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

typedef struct {
    ticks_t interval;
    sys_handler_t callback;
} systick_interval_handler_t;

static sys_handler_t __os_systick_handler = NULL;
static sys_handler_t __os_sysidle_handler = NULL;

static int64_t __systick_timer_callback(async_alarm_t *alarm) {
    systick_interval_handler_t *handler = (systick_interval_handler_t*)alarm->state;
    handler->callback();
    return handler->interval;
}

static void __esp_systick_handler() {
    if (__os_systick_handler != NULL) {
        __os_systick_handler();
    } else {
        // shouldn't get into this state, means we have a handler registered
        // but we've lost our reference to it to unregister it...
        panic("systick handler reference has been lost");
    }
}

static bool __esp_sysidle_handler() {
    if (__os_sysidle_handler != NULL) {
        __os_sysidle_handler();
    } else {
        // shouldn't get into this state, means we have a handler registered
        // but we've lost our reference to it to unregister it...
        panic("sysidle handler reference has been lost");
    }
    return true;
}

code_t hal_sys_idle_register(sys_handler_t sys_handler) {
    if (__os_sysidle_handler != NULL) {
        return error(CODE_INVALID_STATE, "sysidle handler already set");
    }

    hal_if_try (esp_register_freertos_idle_hook(__esp_sysidle_handler)) {
        __os_sysidle_handler = sys_handler;
        return CODE_SUCCESS;
    } else {
        return _os_code;
    }
}

code_t hal_sys_tick_register(sys_handler_t sys_handler, ticks_t interval) {
    if (interval > 0) {
        warn("systick interval cannot be specified on esp32, it is controlled by freertos");
    }

    if (__os_systick_handler != NULL) {
        return error(CODE_INVALID_STATE, "systick handler already set");
    }

    hal_if_try (esp_register_freertos_tick_hook(sys_handler)) {
        __os_systick_handler = sys_handler;
        return CODE_SUCCESS;
    } else {
        return _os_code;
    }

    // typedef bool (*esp_freertos_idle_cb_t)(void);
    // async_alarm_t *systick_alarm = mem->alloc(sizeof(async_alarm_t));
    // systick_handler = mem->alloc(sizeof(systick_interval_handler_t));
    // systick_handler->interval = interval;
    // systick_handler->callback = sys_handler;
    // async_alarm_init(systick_alarm, __systick_timer_callback, systick_handler);
    // async_alarm_set_rel(systick_alarm, interval);
}

// static hw_timer_t *systick_timer = NULL;

// void IRAM_ATTR onSystickTimer() {
//     // Interrupt handler code goes here
// }

// code_t hal_sys_tick_register(sys_handler_t systick_handler, ticks_t interval) {
//     timer_group_config_t timer_group_cfg;
//     timer_config_t timer_cfg;

//     timer_group_cfg.division = 80;  // 80 MHz / (timer period in Hz)
//     timer_group_cfg.counter_dir = TIMER_GROUP_COUNTER_UP;
//     timer_group_cfg.auto_reload = 1;

//     timer_cfg.timer_id = 0;
//     timer_cfg.counter_mode = TIMER_COUNT_UP;
//     timer_cfg.intr_type = TIMER_INTR_MODE_PERIODIC;

//     systick_timer = timer_init(TIMER_GROUP0, &timer_group_cfg, &timer_cfg);
//     timer_alarm_write(systick_timer, 1000000);  // 1-second period
//     timer_alarm_enable(systick_timer);
//     timer_isr_register(systick_timer, onSystickTimer, 0);

//     return CODE_SUCCESS;
// }

#endif