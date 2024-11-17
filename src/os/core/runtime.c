#include "t3/runtime.h"
#include "t3/core/containers/hashtable.h"


#if OS_CAPS(CORE_RUNTIME)

static hashtable_t __disposable_reg;

// TODO: add a way to register runtime info for basic types
// maybe code generated?
code_t disposable(void *impl, void(*dispose)(void *impl)) {
    validate(impl != NULL && dispose != NULL);

    if (!hashtable_is_initialized(&__disposable_reg)) {
        hashtable_config_t config = hashtable_config_default();
        config.key_type = HASHTABLE_KEY_PTR;
        config.size_hint = 32;
        debug_name_set(&config, "disposable_reg");
        
        hashtable_init(&__disposable_reg, &config);
    }

    hashtable_insert(&__disposable_reg, impl, dispose);
}



runtime_obj_t *runtime_obj_create(runtime_info_t *runtime, void *impl, bool was_allocated) {
    runtime_obj_t *self = mem->alloc(sizeof(runtime_obj_t));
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
        mem->free(self);
        return true;
    } else {
        return false;
    }
}

#endif