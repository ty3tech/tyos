#pragma once



#include "t3/core.h"
#include "t3/hal/atomic.h"

#if OS_CAPS(CORE_ATOMIC)


atomic_op_t *atomic_transient_begin();
atomic_op_t *atomic_transient_begin_timout(ticks_t wait_timeout);
code_t atomic_transient_end(atomic_op_t *op);


atomic_op_t *atomic_op_create();
code_t atomic_op_init(atomic_op_t *op);
code_t atomic_op_begin(atomic_op_t *self);
code_t atomic_op_begin_timeout(atomic_op_t *self, ticks_t wait_timeout);
code_t atomic_op_end(atomic_op_t *self);
bool atomic_op_is_active(atomic_op_t *self);
bool atomic_op_is_transient(atomic_op_t *self);
void atomic_op_dispose(atomic_op_t *op);
void __init_atomic_ops();
bool __atomic_ops_initialized();

#endif