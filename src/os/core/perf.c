#include "t3/perf.h"
#include "t3/core/log.h"
#include "t3/sys/kernel.h"


#if OS_CAPS(CORE_PERF)

#define PERF_GROUP_DEFAULT_NAME "__default"

hashtable_t perf_groups;
static ticks_t __auto_print_interval = 0;
static id32_t __auto_print_func_id = 0;
static bool __perf_counters_enabled = true;
log_config_t __perf_log_config = LOG_CONFIG(
    .print_severity = false,
    .print_tag = false
);



/******** PERF_GROUP *********/
perf_group_t *perf_group_find_or_create(const char *name) {
    perf_group_t *group = NULL;
    if (name == NULL) {
        name = PERF_GROUP_DEFAULT_NAME;
    }
    if (hashtable_try_get(&perf_groups, (ptr_t)name, (void **)&group)) {
        return group;
    }
    group = perf_group_create(name);
    if (group == NULL) {
        error(CODE_ALLOC_FAIL, "failed to create perf group %s", name);
        return NULL;
    }
    if_not_try(hashtable_insert(&perf_groups, (ptr_t)name, group)) {
        FREE(group);
        error(CODE_ERROR, "failed to insert perf group %s into hashtable", name);
        return NULL;
    }
    return group;
}

perf_group_t *perf_group_create(const char *name) {
    perf_group_t *group = MALLOC(sizeof(perf_group_t));
    if (group == NULL) {
        return NULL;
    }
    if_not_try(perf_group_init(group, name)) {
        FREE(group);
        return NULL;
    }
    return group;
}

code_t perf_group_init(perf_group_t *group, const char *name) {
    if (group == NULL) {
        return CODE_NULL_REF;
    }
    group->name = name;
    group->auto_print_interval = 0;
    group->auto_print_func_id = 0;
    group->auto_print_enabled = false;
    hashtable_init(&group->counters, &HASHTABLE_CONFIG(.key_type = HASHTABLE_KEY_STR));
    return CODE_SUCCESS;
}

code_t perf_group_add_counter(perf_group_t *group, perf_counter_t *counter) {
    if (group == NULL || counter == NULL) {
        return CODE_NULL_REF;
    }
    if (hashtable_contains_key(&group->counters, (ptr_t)counter->name)) {
        return error(CODE_DUPLICATE, "perf_counter %s already exists in group %s", counter->name, group->name);
    }
    hashtable_insert(&group->counters, (ptr_t)counter->name, counter);
    return CODE_SUCCESS;
}

void perf_group_print_by_name(const char *group_name) {
    if (!__perf_counters_enabled) {
        return;
    }

    if (group_name == NULL) {
        group_name = PERF_GROUP_DEFAULT_NAME;
    }

    perf_group_t *group = hashtable_get(&perf_groups, (ptr_t)group_name);

    if (group == NULL) {
        return;
    }

    perf_group_print(group);
}

void perf_group_print(perf_group_t *group) {
    if (!__perf_counters_enabled) {
        return;
    }

    if (group == NULL) {
        return;
    }

    log_info(&__perf_log_config, ">>>> PERF GROUP BEGIN: %s <<<<", group->name);
    iterator_t itr;
    hashtable_get_iterator(&group->counters, &itr, ITERATOR_TARGET_ITEM_VALUE, ITERATOR_ITEM_TYPE_ACTIVE, ITERATOR_DIR_FORWARD);
    
    while (iterator_next(&itr)) {
        perf_counter_t *counter = (perf_counter_t *)itr.current;
        if (counter == NULL) {
            continue;
        }
        perf_counter_print(counter);
    }
    log_info(&__perf_log_config, ">>>> PERF GROUP END: %s <<<<", group->name);
}

static void __auto_print_group_invoke(timed_func_t *timer) {
    perf_group_t *perf_group = (perf_group_t *)timer->state;
    if (perf_group == NULL) {
        return;
    }
    perf_group_print(perf_group);
}

code_t perf_group_set_auto_print(const char *group_name, ticks_t interval) {
    perf_group_t *perf_group = perf_group_find_or_create(group_name);

    if (perf_group == NULL) {
        return error(CODE_NOT_FOUND, "perf_group %s not found", group_name);
    }
    
    if (perf_group->auto_print_interval == interval) {
        return CODE_NO_CHANGE;
    }

    perf_group->auto_print_interval = interval;

    if (!__perf_counters_enabled) {
        // if the perf counters are disabled, capture the requested interval but don't set the timer
        return CODE_PARTIAL_SUCCESS;
    }

    if (interval > 0) {
        perf_group->auto_print_func_id = os_reg_func_delay(perf_group->auto_print_func_id, interval, 
            interval, PRIORITY_DEFAULT, __auto_print_group_invoke, perf_group);
    } else if (perf_group->auto_print_func_id != 0) {
        if_try(os_stop_timed_func(perf_group->auto_print_func_id)) {
            perf_group->auto_print_func_id = 0;
        } else {
            return error(_os_code, "failed to stop auto print function for group %s", group_name);
        }
    }
    return CODE_SUCCESS;
}




/******** PERF_COUNTER *********/
perf_counter_t *perf_counter_create(const char *name, const char *group_name, const char *file, uint32_t start_line, const char *func_name, ptr_t start_addr) {
    perf_counter_t *counter = MALLOC(sizeof(perf_counter_t));
    if (counter == NULL) {
        return NULL;
    }
    if_not_try(perf_counter_init(counter, name, group_name, file, start_line, func_name, start_addr)) {
        FREE(counter);
        return NULL;
    }
    
    return counter;
}

code_t perf_counter_init(perf_counter_t *counter, const char *name, const char *group_name, const char *file, uint32_t start_line, const char *func_name, ptr_t start_addr) {
    validatec(counter != NULL, CODE_NULL_REF);
    validatec(name != NULL, CODE_NULL_REF);

    if (group_name == NULL) {
        group_name = PERF_GROUP_DEFAULT_NAME;
    }

    counter->name = name;
    counter->group = group_name;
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

    if (group_name != NULL) {
        perf_group_t *perf_group;

        if (!hashtable_try_get(&perf_groups, (ptr_t)group_name, (void **)&perf_group)) {
            perf_group = perf_group_create(group_name);
            if (perf_group == NULL) {
                return error(CODE_ALLOC_FAIL, "Failed to create perf group");
            }
        }
        
        if (perf_group != NULL) {
            return perf_group_add_counter(perf_group, counter);
        }
    }

    return CODE_SUCCESS;
}

void perf_counter_print(perf_counter_t *counter) {
    log_info(&__perf_log_config, "   >    %s: avg_time=%.2lfms | calls=%lu | min_time=%.2lfms | max_time=%.2lfms | total_time=%.2lfs",
        counter->name, 
        time_convert(counter->avg_time, TIME_PREC_TICKS, TIME_PREC_MS),
        counter->call_count,
        time_convert(counter->min_time, TIME_PREC_TICKS, TIME_PREC_MS),
        time_convert(counter->max_time, TIME_PREC_TICKS, TIME_PREC_MS),
        time_convert(counter->total_time, TIME_PREC_TICKS, TIME_PREC_S)
    );
}




/******** GLOBAL PERF_COUNTERS *********/
void perf_counters_print() {
    if (!__perf_counters_enabled) {
        return;
    }
    iterator_t itr;
    hashtable_get_iterator(&perf_groups, &itr, ITERATOR_TARGET_ITEM_VALUE, ITERATOR_ITEM_TYPE_ACTIVE, ITERATOR_DIR_FORWARD);

    log_info(&__perf_log_config, ">>>> PERF COUNTERS BEGIN <<<<");
    
    while (iterator_next(&itr)) {
        perf_counter_t *counter = (perf_counter_t *)itr.current;
        if (counter == NULL) {
            continue;
        }
        perf_counter_print(counter);
    }
    
    log_info(&__perf_log_config, ">>>> PERF COUNTERS END <<<<");
}

static void __auto_print_invoke(timed_func_t *timer) {
    perf_counters_print();
}

void perf_counters_set_auto_print(ticks_t interval) {
    if (__auto_print_interval == interval) {
        return;
    }

    __auto_print_interval = interval;

    if (!__perf_counters_enabled) {
        return;
    }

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

    hashtable_init(&perf_groups, &config);
}

STARTUP_TASK(__perf_init, PRIORITY_MAX - 5, NULL);

#endif