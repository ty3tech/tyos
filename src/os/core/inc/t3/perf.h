#pragma once


#include "t3/sys/core.h"
#include "t3/core/time.h"
#include "t3/containers/hashtable.h"


#if OS_CAPS(CORE_PERF)

typedef struct {
    const char *name;
    const char *file;
    const char *func_name;
    const char *group;
    uint32_t start_line;
    uint32_t end_line;
    ptr_t start_addr;
    ptr_t end_addr;
    len_t call_count;
    ticks_t total_time;
    ticks_t min_time;
    ticks_t max_time;
    ticks_t avg_time;
    bool is_open;
} perf_counter_t;

typedef struct {
    const char *name;
    hashtable_t counters;
    ticks_t auto_print_interval;
    id32_t auto_print_func_id;
    bool auto_print_enabled;
} perf_group_t;

extern hashtable_t perf_groups;

perf_group_t *perf_group_find_or_create(const char *name);
perf_group_t *perf_group_create(const char *name);
code_t perf_group_init(perf_group_t *group, const char *name);
code_t perf_group_add_counter(perf_group_t *group, perf_counter_t *counter);
void perf_group_print(perf_group_t *group);
code_t perf_group_set_auto_print(const char *group_name, ticks_t interval);

perf_counter_t *perf_counter_create(const char *name, const char *group, const char *file, uint32_t start_line, const char *func_name, ptr_t start_addr);
code_t perf_counter_init(perf_counter_t *counter, const char *name, const char *group, const char *file, uint32_t start_line, const char *func_name, ptr_t start_addr);
void perf_counter_print(perf_counter_t *counter);

void perf_counters_print();
void perf_counters_set_auto_print(ticks_t interval);
void perf_counters_set_enabled(bool enabled);



#define PROF_BEGIN(_name, _group_name) \
    { \
        ticks_t __prof_start = 0; \
        perf_group_t *__perf_group = perf_group_find_or_create(_group_name); \
        perf_counter_t *__prof; \
        if (__perf_group == NULL) { \
            warn("!! %s: failed to create or find perf group %s", #_name, _group_name); \
        } else { \
            if (!hashtable_try_get(&__perf_group->counters, (ptr_t)#_name, (void **)&__prof)) { \
                __prof = perf_counter_create(#_name, _group_name, __FILE__, __LINE__, __func__, __builtin_return_address(0)); \
            } \
            if (__prof == NULL) { \
                warn("!! %s: failed to create perf counter %s", #_name, _group_name); \
            } else if (__prof->is_open) { \
                warn("!! %s: profiler was never closed! (%s::%d)", #_name, __FILE__, __LINE__); \
                __prof->is_open = false; \
            } \
            __prof_start = hal_get_ticks(); \
        }


#define PROF_END() \
        if (__prof != NULL) { \
            __prof->call_count++; \
            ticks_t __prof_end = hal_get_ticks(); \
            ticks_t __prof_duration = __prof_end - __prof_start; \
            __prof->total_time += __prof_duration; \
            if (__prof->min_time > __prof_duration) { \
                __prof->min_time = __prof_duration; \
            } \
            if (__prof->max_time < __prof_duration) { \
                __prof->max_time = __prof_duration; \
            } \
            __prof->avg_time = __prof->total_time / __prof->call_count; \
            __prof->end_line = __LINE__; \
            __prof->end_addr = __builtin_return_address(0); \
            __prof->is_open = false; \
        } \
    }

#define PROF_FUNC(_name, _group_name, ...) \
    PROF_BEGIN(_name, _group_name); \
    _name(__VA_ARGS__); \
    PROF_END();

#else
#define PROF_BEGIN(_name, _group_name) 
#define PROF_END() 
#define PROF_FUNC(_name, _group_name, ...) _name(__VA_ARGS__)
#endif
