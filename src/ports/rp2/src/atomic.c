#include "t3/rp2/core.h"
#include "t3/sys/thread.h"
#include "t3/hal/atomic.h"


#if OS_CAPS(CORE_ATOMIC)

#include "pico/sync.h"


typedef struct {
    spin_lock_t *lock;
    uint32_t status;
} rp2_atomic_op_t;


#if STATIC_TRANSIENT_OPS
rp2_atomic_op_t __static_transient_ops[MAX_TRANSIENT_OPS];
static uint8_t __transient_op_index = 0;
#endif


static bool spin_lock_num_is_valid(uint spin_lock_num) {
    return spin_lock_num > 0 && spin_lock_num < NUM_SPIN_LOCKS;
}

static bool spin_lock_is_valid(spin_lock_t *spin_lock) {
    return spin_lock != NULL && spin_lock_num_is_valid(spin_lock_get_num(spin_lock));
}

static code_t __validate_op(rp2_atomic_op_t *op) {
    if (op == NULL) {
        return error(CODE_NULL_REF, "rp2_atomic_op_t is NULL");
    }
    if (!spin_lock_is_valid(op->lock)) {
        return error(CODE_INVALID_STATE, "Invalid spin lock");
    }
    return CODE_SUCCESS;
}
    
static code_t __hal_atomic_op_init(atomic_op_t *op, bool init_transient) {
#if STATIC_TRANSIENT_OPS
    // Allocate a static transient op if available and needed
    if (op->flags & ATOMIC_OP_FLAG_TRANSIENT && op->impl == NULL) {
        if (__transient_op_index < MAX_TRANSIENT_OPS) {
            op->impl = &__static_transient_ops[__transient_op_index++];
        } else {
            return error(CODE_OUT_OF_MEMORY, "No available static transient ops");
        }
    }
#endif
    if (op->flags & ATOMIC_OP_FLAG_TRANSIENT && !init_transient) {
        // do not assign a lock for transient ops until they are actually used
        // static allocation of impl will have already happened if available
        // but transients only receive a lock when actually used, and lose it after
        return CODE_NO_CHANGE;
    } else {
        uint lock_num = (uint)spin_lock_claim_unused(true);
        spin_lock_t *lock = spin_lock_instance(lock_num);

        if (!spin_lock_is_valid(lock)) {
            return error(CODE_INVALID_STATE, "Invalid spin lock: %p", lock);
        }

        rp2_atomic_op_t *impl = op->impl;
        if (impl == NULL) {
            impl = mem->alloc(sizeof(rp2_atomic_op_t));
        }
        impl->lock = lock;
        impl->status = 0;
        op->impl = impl;
    }
    return CODE_SUCCESS;
}

code_t hal_atomic_op_init(atomic_op_t *op) {
    return __hal_atomic_op_init(op, false);
}

code_t hal_atomic_op_begin(atomic_op_t *op) {
    if (op->flags & ATOMIC_OP_FLAG_TRANSIENT) {
        __hal_atomic_op_init(op, true);
    }

    rp2_atomic_op_t *impl = (rp2_atomic_op_t *)op->impl;

    try_fail(__validate_op(impl));

    if (has_all_flags(op->flags, ATOMIC_OP_FLAG_DISABLE_IRQ)) {
        impl->status = spin_lock_blocking(impl->lock);
    } else {
        impl->status = 0;
        spin_lock_unsafe_blocking(impl->lock);
    }
    
    return CODE_SUCCESS;
}

code_t hal_atomic_op_end(atomic_op_t *op) {
    rp2_atomic_op_t *impl = (rp2_atomic_op_t *)op->impl;
    
    try_fail(__validate_op(impl));

    if (has_all_flags(op->flags, ATOMIC_OP_FLAG_DISABLE_IRQ)) {
        spin_unlock(impl->lock, impl->status);
    } else {
        if (impl->status != 0) {
            error(CODE_INVALID_STATE, "unsafe atomic_op_t ended with non-zero status: %u. this indicates that IRQ was disabled and is now not being re-enabled!", impl->status);
        }
        spin_unlock_unsafe(impl->lock);
    }

    impl->status = 0;

    if (op->flags & ATOMIC_OP_FLAG_TRANSIENT) {
        spin_lock_unclaim(spin_lock_get_num(impl->lock));
        impl->lock = NULL;
    }

    return CODE_SUCCESS;
}

void hal_atomic_op_dispose(atomic_op_t *op) {
    if (op->flags & ATOMIC_OP_FLAG_ACTIVE) {
        error(CODE_INVALID_STATE, "atomic_op_t being disposed is still active");
    }
    
    if (op->impl != NULL) {
        rp2_atomic_op_t *impl = (rp2_atomic_op_t *)op->impl;

        if (impl->lock != NULL && spin_lock_is_valid(impl->lock)) {
            if (op->flags & ATOMIC_OP_FLAG_TRANSIENT) {
                warn("disposing transient atomic_op_t with lock still assigned");
            }
            uint lock_num = spin_lock_get_num(impl->lock);
            if (spin_lock_is_claimed(lock_num)) {
                warn("disposing atomic_op_t with claimed lock!");
                spin_lock_unclaim(lock_num);
            }
            impl->lock = NULL;
        }

#if STATIC_TRANSIENT_OPS
        if (op->flags & ATOMIC_OP_FLAG_TRANSIENT) {
            // If static transient ops are used, we simply return here without disposing,
            // the memory is statically allocated and should not be freed here.
            impl->status = 0;
            return;
        }
#endif

        FREE(op->impl);
        op->impl = NULL;
    }
}

#endif