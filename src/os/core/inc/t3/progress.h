#pragma once


#include "t3/core.h"
#include "t3/core/events.h"


#define PROGRESS_WARN_ON_OVERAGE 1

typedef enum {
    // clamp the progress to the max value and ignore the overage
    PROGRESS_OVERAGE_BEHAVIOR_CLAMP,
    // allow the progress to exceed the max value
    PROGRESS_OVERAGE_BEHAVIOR_ALLOW,
    // error if the progress exceeds the max value
    PROGRESS_OVERAGE_BEHAVIOR_ERROR,
} progress_overage_behavior_t;

typedef struct {
    debug_name();
    int step_size;
    int max;
    int current;
    int status;
    const char *msg;
    progress_overage_behavior_t overage_behavior; 
#if OS_CAPS(CORE_EVENTS)
    event_t on_finished;
    event_t on_update;
#endif
} progress_t;


progress_t *progress_create(int step_size, int max, progress_overage_behavior_t overage_behavior,
     int init_status, const char *init_msg);
code_t progress_init(progress_t *self, int step_size, int max, progress_overage_behavior_t overage_behavior, 
    int init_status, const char *init_msg);
code_t progress_increment(progress_t *self, int steps, int status, const char *msg);
code_t progress_set_current(progress_t *self, int current, int status, const char *msg);
code_t progress_set_max(progress_t *self, int max);
void progress_set_status(progress_t *self, int status);
void progress_increment_status(progress_t *self);
float progress_get_pct(progress_t *self);
bool progress_is_finished(progress_t *self);
void progress_set_msg(progress_t *self, const char *msg);
