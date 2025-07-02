#include "t3/progress.h"
#include "t3/core/mem.h"
#include "t3/core/log.h"


progress_t *progress_create(int step_size, int max_steps, int init_status, int end_status, progress_end_marker_t end_marker, 
    progress_overage_behavior_t overage_behavior, const char *init_msg) {
    progress_t *self = MALLOC(sizeof(progress_t));
    if (self == NULL) {
        return NULL;
    }
    if_not_try(progress_init(self, step_size, max_steps, init_status, end_status, end_marker, overage_behavior, init_msg)) {
        mem->free(self);
        return NULL;
    }
    
    return self;
}

code_t progress_init(progress_t *self, int step_size, int max_steps, int init_status, int end_status, progress_end_marker_t end_marker, 
    progress_overage_behavior_t overage_behavior, const char *init_msg) {
    validate(self != NULL);
    validate(step_size != 0);
    validate(max_steps != 0);

    self->current = 0;
    self->overage_behavior = overage_behavior;
    self->end_marker = end_marker;
    self->end_status = end_status;
    self->step_size = step_size;
    try_fail(progress_set_max(self, max_steps));

    self->status = init_status;
    self->msg = init_msg;

    debug_name_set(self, "progress");

#if OS_CAPS(CORE_EVENTS)
    event_init(&self->on_update);
    event_init(&self->on_finished);
#endif

    return CODE_SUCCESS;
}

code_t progress_set_current(progress_t *self, int current, int status, const char *msg) {
    if ((self->max > 0 && current > self->max) || (self->max < 0 && current < self->max)) {
        if (self->overage_behavior == PROGRESS_OVERAGE_BEHAVIOR_ERROR) {
            return error(CODE_INVALID_ARGS, "progress_set_current: current %i is greater than max %i", current, self->max);
        } else if (self->overage_behavior == PROGRESS_OVERAGE_BEHAVIOR_CLAMP) {
#if PROGRESS_WARN_ON_OVERAGE
            warn("progress_set_current: current %i is greater than max %i, clamping to max", current, self->max);
#endif
            current = self->max;
        } else if (self->overage_behavior == PROGRESS_OVERAGE_BEHAVIOR_ALLOW) {
            // do nothing, allow the overage
#if PROGRESS_WARN_ON_OVERAGE
            warn("progress_set_current: current %i is greater than max %i, allowing overage", current, self->max);
#endif
        } else {
            return error(CODE_INVALID_ARGS, "progress_set_current: invalid overage behavior %i", self->overage_behavior);
        }
        warn("progress_set_current: current %i is greater than max %i", current, self->max);
        // return error(CODE_INVALID_ARGS, "progress_set_current: current %i is greater than max %i", current, self->max);
    }

    verbose("progress[%s]: %i => %i: msg=%s", debug_name_get(self), current, status, msg);

    self->current = current;
    self->status = status;
    self->msg = msg;

#if OS_CAPS(CORE_EVENTS)
    event_emit(&self->on_update, self, NULL);
    
    if (progress_is_finished(self)) {
        event_emit(&self->on_finished, self, NULL);
    }
#endif

    return CODE_SUCCESS;
}

code_t progress_increment(progress_t *self, int steps, int status, const char *msg) {
    return progress_set_current(self, self->current + (steps * self->step_size), status, msg);
}

code_t progress_set_max(progress_t *self, int max) {
    validate(self != NULL);

    if (max == 0) {
        return CODE_INVALID_PARAM;
    }

    if (max > 0 && self->step_size <= 0) {
        return error(CODE_INVALID_ARGS, "progress_set_max: step_size must be positive when max is positive");
    } else if (max < 0 && self->step_size >= 0) {
        return error(CODE_INVALID_ARGS, "progress_set_max: step_size must be negative when max is negative");
    }
    
    self->max = max;
    if ((max > 0 && self->current > self->max) || (max < 0 && self->current < self->max)) {
        return progress_set_current(self, self->max, self->status, self->msg);
    } 

    return CODE_SUCCESS;
}

float progress_get_pct(progress_t *self) {
    if (self == NULL) {
        error(CODE_NULL_REF, "progress_set_msg: progress is NULL");
        return 0;
    }
    if (self->max == 0) {
        return 0;
    }
    return (float)self->current / (float)self->max;
}

code_t progress_set_status(progress_t *self, int status) {
    if (self == NULL) {
        return error(CODE_NULL_REF, "progress_set_msg: progress is NULL");
    }
    return progress_set_current(self, self->current, status, self->msg);
}

code_t progress_increment_status(progress_t *self) {
    return progress_set_status(self, self->status + 1);
}

// TODO: what's the expectation here if progress == NULL? 
// same question as with cr_is_finished
// if it's NULL it could be considered finished and disposed and NULL'd out...
// or it could be considered !finished because it's not running and/or hasn't run yet...
// ideally the caller would check for NULL before calling this function and handle that scenario accordingly
bool progress_is_finished(progress_t *self) {
    if (self == NULL) {
        return false;
    }

    if (self->end_marker == PROGRESS_END_MARKER_STEP || self->end_marker == PROGRESS_END_MARKER_ANY) {
        if (self->max > 0 && self->current >= self->max) {
            return true;
        } else if (self->max < 0 && self->current <= self->max) {
            return true;
        }
    } else if (self->end_marker == PROGRESS_END_MARKER_STATUS || self->end_marker == PROGRESS_END_MARKER_ANY) {
        if (self->status >= self->end_status) {
            return true;
        }
    } else {
        error(CODE_INVALID_ARGS, "progress_is_finished: invalid end_marker %i", self->end_marker);
    }
    return false;
}

void progress_set_msg(progress_t *self, const char *msg) {
    if (self == NULL) {
        error(CODE_NULL_REF, "progress_set_msg: progress is NULL");
        return;
    }
    self->msg = msg;
}