#pragma once



#include "t3/core.h"
#include "t3/hal/atomic.h"


#if OS_CAPS(CORE_ATOMIC)





atomic_op_t *atomic_transient_begin();
atomic_op_t *atomic_transient_begin_unsafe();
atomic_op_t *atomic_transient_begin_timeout(ticks_t wait_timeout);
atomic_op_t *atomic_transient_begin_unsafe_timeout(ticks_t wait_timeout);
code_t atomic_transient_end(atomic_op_t *op);


atomic_op_t *atomic_op_create();
code_t atomic_op_init(atomic_op_t *op);
code_t atomic_op_begin(atomic_op_t *self);
code_t atomic_op_begin_unsafe(atomic_op_t *self);
code_t atomic_op_begin_timeout(atomic_op_t *self, ticks_t wait_timeout);
code_t atomic_op_begin_unsafe_timeout(atomic_op_t *self, ticks_t wait_timeout);
code_t atomic_op_end(atomic_op_t *self);
bool atomic_op_is_active(atomic_op_t *self);
bool atomic_op_is_transient(atomic_op_t *self);
void atomic_op_dispose(atomic_op_t *op);
void __init_atomic_ops();
bool __atomic_ops_initialized();


lock_t *lock_create(ptr_t owner);
// TODO: we have a naming conflict with rp2 sdk...
code_t lock_initialize(lock_t *self, ptr_t owner);
code_t lock_copy(lock_t *dest, lock_t *src, ptr_t owner, bool deep_copy);
code_t lock_reset(lock_t *self, ptr_t owner);
code_t lock_configure(lock_t *self, ptr_t owner, lock_config_t *config, atomic_op_t **global_op);
code_t lock_acquire(lock_t *self, ptr_t owner);
code_t lock_release(lock_t *self, ptr_t owner);
void lock_dispose(lock_t *self, ptr_t owner);

bool lock_config_is_valid(lock_config_t *self);


#endif