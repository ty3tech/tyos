#include "t3/core/log.h"
#include "t3/rp2/time.h"
// #include "hardware/clocks.h"


#if OS_CAPS(CORE_TIME)

#include "pico/stdlib.h"
#include "hardware/pll.h"
#include "hardware/clocks.h"
#include "hardware/timer.h"
#include "hardware/structs/pll.h"
#include "hardware/structs/clocks.h"
#include "pico/multicore.h"
#include "pico/runtime_init.h"


static hashtable_t __alarms = {0};


void measure_freqs(void) {
    uint f_pll_sys = frequency_count_khz(CLOCKS_FC0_SRC_VALUE_PLL_SYS_CLKSRC_PRIMARY);
    uint f_pll_usb = frequency_count_khz(CLOCKS_FC0_SRC_VALUE_PLL_USB_CLKSRC_PRIMARY);
    uint f_rosc = frequency_count_khz(CLOCKS_FC0_SRC_VALUE_ROSC_CLKSRC);
    uint f_clk_sys = frequency_count_khz(CLOCKS_FC0_SRC_VALUE_CLK_SYS);
    uint f_clk_peri = frequency_count_khz(CLOCKS_FC0_SRC_VALUE_CLK_PERI);
    uint f_clk_usb = frequency_count_khz(CLOCKS_FC0_SRC_VALUE_CLK_USB);
    uint f_clk_adc = frequency_count_khz(CLOCKS_FC0_SRC_VALUE_CLK_ADC);
#if __RP2040__
    uint f_clk_rtc = frequency_count_khz(CLOCKS_FC0_SRC_VALUE_CLK_RTC);
#elif __RP2350__
    uint f_clk_rtc = frequency_count_khz(CLOCKS_FC0_SRC_VALUE_CLK_HSTX);
#endif
    
    debug("pll_sys  = %dkHz\n", f_pll_sys);
    debug("pll_usb  = %dkHz\n", f_pll_usb);
    debug("rosc     = %dkHz\n", f_rosc);
    debug("clk_sys  = %dkHz\n", f_clk_sys);
    debug("clk_peri = %dkHz\n", f_clk_peri);
    debug("clk_usb  = %dkHz\n", f_clk_usb);
    debug("clk_adc  = %dkHz\n", f_clk_adc);
    debug("clk_rtc  = %dkHz\n", f_clk_rtc);

    // Can't measure clk_ref / xosc as it is the ref
}

code_t hal_time_init() {
    // timer_hw->dbgpause = 0;
    // clocks_init();
    // alarm_pool_init_default();
    // measure_freqs();
    hashtable_config_t config = HASHTABLE_CONFIG();
    config.key_type = HASHTABLE_KEY_INT;

    return hashtable_init(&__alarms, &config);
}

ticks_t hal_get_ticks() {
    return time_us_64();
}

void hal_sleep_ticks(ticks_t ticks) {
    // busy_wait_us(ticks);
    // sleep_ms(ticks / 1000);
    sleep_us(ticks);
}

void hal_sleep_ms(uint32_t ms) {
    sleep_ms(ms);
}

void hal_wait_ticks(ticks_t ticks) {
    busy_wait_us(ticks);
}

void hal_sleep_until(time_measure_t measurement, ticks_t ticks) {
    if (measurement == TIME_MEASURE_ABSOLUTE) {
        sleep_until(ticks);
    } else {
        sleep_us(make_timeout_time_us(ticks));
    }
}

bool wait_for_stream_op(stream_t *stream, char *op_name, void *inst, bool (*op)(void *inst)) {
    if (stream->cfg.timeout == 0) {
        return true;
    }
    stopwatch_timer_t timer = {0};
    stopwatch_timer_init(&timer, &sys.clk, op_name, stream->cfg.timeout, TIME_PREC_TICKS, true);

    while (!op(inst)) {
        if (stopwatch_timer_has_elapsed(&timer)) {
            return false;
        }
        tight_loop_contents();
    }

    return true;
}


typedef int64_t (*rp2_alarm_callback_t)(alarm_id_t id, void *user_data);

static void __hw_alarm_callback(uint alarm_id) {
    // debug("alarm_id: %d", alarm_id);
    async_alarm_t *alarm = hashtable_get(&__alarms, &alarm_id);
    if (alarm == NULL) {
        error(CODE_KEY_NOT_FOUND, "alarm not found: %d", alarm_id);
        return;
    }

    ticks_t repeat = alarm->callback(alarm);

    if (repeat > 0) {
        try(hal_async_alarm_set(alarm, repeat, TIME_MEASURE_RELATIVE));
        // absolute_time_t abs = make_timeout_time_us(repeat);
        // hardware_alarm_set_target(alarm_id, abs);
    } else {
        // hardware_alarm_cancel(alarm_id);
    }
}

void hal_async_alarm_init(struct __async_alarm *alarm) {
    int id = hardware_alarm_claim_unused(false);

    if (id < 0) {
        error(CODE_RESOURCE_UNAVAILABLE, "no hw alarms available");
    } else {
        alarm->id = id;
        hashtable_set(&__alarms, &alarm->id, alarm);
        debug("hw alarm %i claimed", alarm->id);
    }
}

code_t hal_async_alarm_set(async_alarm_t *alarm, ticks_t start, time_measure_t time_measure) {
    absolute_time_t abs;
    // TODO: test this change adding time_measure
    if (time_measure == TIME_MEASURE_RELATIVE) {
        abs = make_timeout_time_us(start);
    } else {
        abs = start;
    }
    
    if (time_reached(abs)) {
        if (has_flags(alarm->flags, ASYNC_ALARM_ALLOW_PAST_TIME)) {
            ticks_t repeat = alarm->callback(alarm);
            if (repeat > 0) {
                return hal_async_alarm_set(alarm, repeat, TIME_MEASURE_RELATIVE);
            } else {
                // TODO: remove from hashtable?
            }
            return CODE_SUCCESS;
        } else if (has_flags(alarm->flags, ASYNC_ALARM_SLIDING_DELAY)) {
            code_t result;
            int start = start > 100 ? start : 100;
            
            do {
                result = hal_async_alarm_set(alarm, start, TIME_MEASURE_RELATIVE);
                start *= 2;
            } while (result == CODE_TIMING_ERROR && start < 10000);
            
            return result;
        } else {
            return CODE_TIMING_ERROR;
        }
    }

    if (alarm->id == INST_NUM_INVALID) {
        int id = hardware_alarm_claim_unused(false);

        if (id < 0) {
            return CODE_RESOURCE_UNAVAILABLE;
        }

        alarm->id = id;
        hashtable_set(&__alarms, &alarm->id, alarm);
    }
    

    hardware_alarm_set_callback(alarm->id, __hw_alarm_callback);
    if (hardware_alarm_set_target(alarm->id, abs)) {
        // true indicates that the alarm is in the past or failed to set
        return CODE_TIMING_ERROR;
    }
    
    // return alarm_pool_add_alarm_in_us(alarm_pool_get_default(), 
    //     abs_time, callback, state, true);
    return CODE_SUCCESS;
}

void hal_async_alarm_cancel(async_alarm_t *alarm) {
    if (alarm->id != INST_NUM_INVALID) {
        // uint alarm_id = alarm->id;
        // alarm->id = INST_NUM_INVALID;
        
        hardware_alarm_cancel(alarm->id);
        // if (hardware_alarm_is_claimed(alarm_id)) {
        //     hardware_alarm_unclaim(alarm_id);
        //     hashtable_delete(&__alarms, &alarm_id);
        //     return true;
        // } else {
        //     return false;
        // }
        // return alarm_pool_cancel_alarm(alarm_pool_get_default(), id);
    }
}

void hal_async_alarm_dispose(async_alarm_t *alarm) {
    if (alarm->id != INST_NUM_INVALID) {
        hal_async_alarm_cancel(alarm);

        if (hardware_alarm_is_claimed(alarm->id)) {
            hardware_alarm_unclaim(alarm->id);
        }

        hashtable_delete(&__alarms, &alarm->id);

        alarm->id = INST_NUM_INVALID;
    }
}


#endif