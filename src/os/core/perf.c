#include "t3/perf.h"
#include "t3/core/log.h"
#include "t3/sys/os.h"


#if OS_CAPS(CORE_PERF)

hashtable_t perf_counters;
static ticks_t __auto_print_interval = 0;
static id32_t __auto_print_func_id = 0;
static bool __perf_counters_enabled = true;
log_config_t __perf_log_config = LOG_CONFIG(
    .print_severity = false,
    .print_tag = false
);

perf_counter_t *perf_counter_create(const char *name, const char *group, const char *file, uint32_t start_line, const char *func_name, ptr_t start_addr) {
    perf_counter_t *counter = MALLOC(sizeof(perf_counter_t));
    if (counter == NULL) {
        return NULL;
    }
    counter->name = name;
    counter->group = group;
    counter->file = file;
    counter->start_line = start_line;
    counter->func_name = func_name;
    counter->start_addr = start_addr;
    counter->end_addr = NULL;
    counter->call_count = 0;
    counter->total_time = 0;
    counter->min_time = UINT64_MAX;
    counter->max_time = 0;
    counter->avg_time = 0;
    counter->is_open = false;

    return counter;
}

void perf_counters_print() {
    if (!__perf_counters_enabled) {
        return;
    }
    iterator_t itr;
    hashtable_get_iterator(&perf_counters, &itr, ITERATOR_TARGET_ITEM_VALUE, ITERATOR_DIR_FORWARD);

    log_info(&__perf_log_config, ">>>> PERF COUNTERS BEGIN <<<<");
    
    while (iterator_next(&itr)) {
        perf_counter_t *counter = (perf_counter_t *)itr.current;
        if (counter == NULL) {
            continue;
        }
        log_info(&__perf_log_config, "   >    %s: avg_time=%.2lfms | calls=%lu | min_time=%.2lfms | max_time=%.2lfms | total_time=%.2lfs",
            counter->name, 
            time_convert(counter->avg_time, TIME_PREC_TICKS, TIME_PREC_MS),
            counter->call_count,
            time_convert(counter->min_time, TIME_PREC_TICKS, TIME_PREC_MS),
            time_convert(counter->max_time, TIME_PREC_TICKS, TIME_PREC_MS),
            time_convert(counter->total_time, TIME_PREC_TICKS, TIME_PREC_S)
        );
    }
    
    log_info(&__perf_log_config, ">>>> PERF COUNTERS END <<<<");
}

static void __auto_print_invoke(timed_func_t *timer) {
    perf_counters_print();
}

void perf_counters_set_auto_print(ticks_t interval) {
    if (!__perf_counters_enabled) {
        return;
    }
    if (__auto_print_interval == interval) {
        return;
    }

    __auto_print_interval = interval;

    if (interval > 0) {
        __auto_print_func_id = os_reg_func_delay(__auto_print_func_id, interval, interval, PRIORITY_DEFAULT, __auto_print_invoke, NULL);
    } else if (__auto_print_func_id != 0) {
        if_try(os_stop_timed_func(__auto_print_func_id)) {
            __auto_print_func_id = 0;
        }
    }
}

void perf_counters_set_enabled(bool enabled) {
    if (enabled == __perf_counters_enabled) {
        return;
    }
    __perf_counters_enabled = enabled;
    if (enabled) {
        if (__auto_print_interval > 0) {
            perf_counters_set_auto_print(time_convert(__auto_print_interval, TIME_PREC_S, TIME_PREC_TICKS));
        }
    } else {
        if (__auto_print_func_id > 0) {
            if_try(os_stop_timed_func(__auto_print_func_id)) {
                __auto_print_func_id = 0;
            }
        }
    }
}

static void __perf_init(void *args) {
    hashtable_config_t config = HASHTABLE_CONFIG();
    config.key_type = HASHTABLE_KEY_STR;

    hashtable_init(&perf_counters, &config);
}

STARTUP_TASK(__perf_init, PRIORITY_MAX - 5, NULL);

#endif