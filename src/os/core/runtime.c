#include "t3/runtime.h"


#if OS_CAPS(CORE_RUNTIME)


runtime_obj_t *runtime_obj_create(runtime_info_t *runtime, void *impl, bool was_allocated) {
    runtime_obj_t *self = talloc(sizeof(runtime_obj_t));
    runtime_obj_init(self, runtime, impl, was_allocated);
    return self;
}

void runtime_obj_init(runtime_obj_t *self, runtime_info_t *runtime, void *impl, bool was_allocated) {
    if (self == NULL) {
        self = runtime_obj_create(runtime, impl, was_allocated);
    } else {
        self->runtime = runtime;
        self->impl = impl;
        self->was_allocated = was_allocated;
    }
}

void runtime_obj_reinit(runtime_obj_t **self, runtime_info_t *runtime, void *impl, bool was_allocated) {
    if (*self == NULL) {
        *self = runtime_obj_create(runtime, impl, was_allocated);
    } else {
        runtime_obj_init(*self, runtime, impl, was_allocated);
    }
}

bool runtime_obj_dispose(runtime_obj_t *self) {
    if (self->was_allocated) {
        if (self->runtime->disposable.dispose != NULL) {
            self->runtime->disposable.dispose(self->impl);
        }
        tfree(self);
        return true;
    } else {
        return false;
    }
}

#endif