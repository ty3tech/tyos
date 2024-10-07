#pragma once

#if CAPS(ATOMIC)

#include "t3/core.h"
#include "t3/hal/atomic.h"




atomic_op_t *atomic_transient_begin();
code_t atomic_transient_end(atomic_op_t *op);


atomic_op_t *atomic_op_create();
void atomic_op_init(atomic_op_t *op);
code_t atomic_op_begin(atomic_op_t *self);
code_t atomic_op_end(atomic_op_t *self);
void atomic_op_dispose(atomic_op_t *op);

#endif