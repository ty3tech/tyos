#pragma once


#include "t3/hal/core.h"

typedef unsigned char atomic_op_flags_t;

#define ATOMIC_OP_FLAG_NONE 0x00
#define ATOMIC_OP_FLAG_ACTIVE 0x01
#define ATOMIC_OP_FLAG_TRANSIENT 0x02
#define ATOMIC_OP_FLAG_ASSIGNED 0x04
#define ATOMIC_OP_FLAG_DISABLE_IRQ 0x08

typedef enum {
    // transient atomic_op_t objects are used for short-lived operations that are not expected to be re-entrant
    // they are stored in a static array and are not disposed of when the operation ends
    ATOMIC_TYPE_TRANSIENT,
    // persistent atomic_op_t objects are used for long-lived operations that may be re-entrant
    // they are stored in dynamic memory and must be disposed of by the user
    ATOMIC_TYPE_PERSISTENT,
} atomic_op_type_t;



typedef struct {
    debug_name();
    ticks_t start;
    id32_t id;
    atomic_op_flags_t flags;
    ticks_t wait_timeout;
    void *impl;
} atomic_op_t;


extern code_t hal_atomic_op_init(atomic_op_t *op);
extern code_t hal_atomic_op_begin(atomic_op_t *op);
extern code_t hal_atomic_op_end(atomic_op_t *op);
extern void hal_atomic_op_dispose(atomic_op_t *op);
extern id32_t hal_atomic_op_assign_id(atomic_op_t *op);