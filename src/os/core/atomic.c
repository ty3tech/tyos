#include "t3/atomic.h"
#include "t3/log.h"


#define STATIC_TRANSIENT_OPS 4

static atomic_op_t __transient_ops[STATIC_TRANSIENT_OPS] = {0};
static unsigned char __transient_op_index = 0;
static idgen_t __atomic_op_idgen = { .__next_id = 1 };

__attribute__((weak))
id32_t hal_atomic_op_assign_id(atomic_op_t *op) {
    return idgen_next(&__atomic_op_idgen);
}

static void __atomic_op_init(atomic_op_t *op, atomic_op_flags_t flags) {
    op->id = 0;
    op->start = 0;
    op->impl = NULL;
    op->flags = flags;
    hal_atomic_op_init(op);
    if (op->id == 0) {
        op->id = hal_atomic_op_assign_id(op);
    }
}



__initializer__(atomic_ops,
    for (int i = 0; i < 4; i++) {
        __atomic_op_init(&__transient_ops[i], ATOMIC_OP_FLAG_TRANSIENT);
    }
)

// __attribute__((constructor))
// void init_transient_ops() {
//     for (int i = 0; i < 4; i++) {
//         __atomic_op_init(&__transient_ops[i], ATOMIC_OP_FLAG_TRANSIENT);
//     }
// }
// STARTUP_TASK(__init_transient_ops, 0)


atomic_op_t *atomic_transient_begin() {
    atomic_op_t *op = NULL;
    int selected;
    for (int i = 0; i < STATIC_TRANSIENT_OPS; i++) {
        selected = wrapi(__transient_op_index + i, 0, STATIC_TRANSIENT_OPS);
        if (__transient_ops[selected].flags & ATOMIC_OP_FLAG_ACTIVE) {
            continue;
        }

        __transient_op_index = wrapi(++__transient_op_index, 0, STATIC_TRANSIENT_OPS);
        
        if (atomic_op_begin(&__transient_ops[selected]) == CODE_SUCCESS) {
            return &__transient_ops[selected];
        }
    }

    return NULL;

    // error(CODE_RESOURCE_UNAVAILABLE, "all transient ops are already active", __transient_op_index);

    // // TODO: if this state is reachable, we need to track these so we can free them
    // // or there will be a memory leak
    // op = atomic_op_create();
    // atomic_op_begin(op);
    // return op;
}

static code_t __atomic_op_end(atomic_op_t *self) {
    self->flags &= ~ATOMIC_OP_FLAG_ACTIVE;
    return hal_atomic_op_end(self);
}

code_t atomic_transient_end(atomic_op_t *self) {
    code_t result = __atomic_op_end(self);
    atomic_op_dispose(self);
    return result;
}

atomic_op_t *atomic_op_create() {
    atomic_op_t *op = talloc(sizeof(atomic_op_t));
    atomic_op_init(op);
    return op;
}

void atomic_op_init(atomic_op_t *self) {
    __atomic_op_init(self, ATOMIC_OP_FLAG_ASSIGNED);
}

code_t atomic_op_begin(atomic_op_t *self) {
    self->flags |= ATOMIC_OP_FLAG_ACTIVE | ATOMIC_OP_FLAG_ASSIGNED;
    return hal_atomic_op_begin(self);
}

code_t atomic_op_end(atomic_op_t *self) {
    if (self->flags & ATOMIC_OP_FLAG_TRANSIENT) {
        error(CODE_INVALID_ACTION, "transient atomic operations should call atomic_transient_end");
        return atomic_transient_end(self);
    } else {
        return __atomic_op_end(self);
    }
}

bool atomic_op_is_active(atomic_op_t *self) {
    return self->flags & ATOMIC_OP_FLAG_ACTIVE;
}

void atomic_op_dispose(atomic_op_t *self) {
    self->flags &= ~ATOMIC_OP_FLAG_ASSIGNED;
    hal_atomic_op_dispose(self);
    if (self->flags & ATOMIC_OP_FLAG_TRANSIENT) {
        for (int i = 0; i < 4; i++) {
            if (&__transient_ops[i] == self) {
                return;
            }
        }
        // if we get here, we need to free the memory, or make the transient list dynamic so we can expand it
    }
    tfree(self);
}
