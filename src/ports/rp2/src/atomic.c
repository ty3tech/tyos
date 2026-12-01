#include "t3/rp2/core.h"
#include "t3/sys/thread.h"
#include "t3/hal/atomic.h"


#if OS_CAPS(CORE_ATOMIC)

#include "pico/sync.h"


static code_t __hal_atomic_op_init(atomic_op_t *op, bool init_transient) {
    if (op->flags & ATOMIC_OP_FLAG_TRANSIENT && !init_transient) {
        // Do nothing until used in case these are statically pre-allocated
    } else {
        critical_section_t *cs = mem->alloc(sizeof(critical_section_t));
        critical_section_init(cs);
        cs->save = 0;
        op->impl = cs;
        op->id = (id32_t)*cs->spin_lock;
    }
    return CODE_SUCCESS;
}

code_t hal_atomic_op_init(atomic_op_t *op) {
    return __hal_atomic_op_init(op, false);
}

code_t hal_atomic_op_begin(atomic_op_t *op) {
    if (op->flags & ATOMIC_OP_FLAG_TRANSIENT) {
        __hal_atomic_op_init(op, true);
        int lock_num = spin_lock_claim_unused(true);
        if (lock_num == -1) {
            return error(CODE_NULL_REF, "Failed to get spin lock instance");
        }
        spin_lock_t *inst = spin_lock_instance(lock_num);
        op->id = lock_num;

        if (op->flags & ATOMIC_OP_FLAG_DISABLE_IRQ) {
            uint32_t status = spin_lock_blocking(inst);
            op->impl = (void*)status;
        } else {
            op->impl = (void*)inst;
            spin_lock_unsafe_blocking(inst);
        }
    } else {
        if (op->impl == NULL) {
            return error(CODE_NULL_REF, "atomic_op_t not initialized");
        }
        critical_section_enter_blocking(op->impl);
    }

    return CODE_SUCCESS;
}

code_t hal_atomic_op_end(atomic_op_t *op) {
    if (op->impl == NULL) {
        return error(CODE_NULL_REF, "atomic_op_t not initialized");
    }

    if (op->flags & ATOMIC_OP_FLAG_TRANSIENT) {
        uint32_t lock_num = op->id;
        spin_lock_t *inst = spin_lock_instance(lock_num);

        if (inst != op->impl) {
            return error(CODE_INVALID_STATE, "atomic_op_t not in the same instance: %p != %p", inst, op->impl);
        }

        if (op->flags & ATOMIC_OP_FLAG_DISABLE_IRQ) {
            uint32_t status = (uint32_t)op->impl;
            spin_unlock(inst, status);
        } else {
            spin_unlock_unsafe(inst);
        }
        spin_lock_unclaim(lock_num);
        op->impl = NULL;
        op->id = 0;
    } else {
        critical_section_exit(op->impl);
    }

    return CODE_SUCCESS;
}

void hal_atomic_op_dispose(atomic_op_t *op) {
    if (op->flags & ATOMIC_OP_FLAG_ACTIVE) {
        error(CODE_INVALID_STATE, "atomic_op_t being disposed is still active");
    }
    if (op->impl != NULL) {
        if (op->flags & ATOMIC_OP_FLAG_TRANSIENT) {
            error(CODE_INVALID_STATE, "transient atomic being disposed still has active components");
            hal_atomic_op_end(op);
        } else {
            critical_section_deinit(op->impl);
            mem->free(op->impl);
            op->impl = NULL;
        }
    }
}

#endif