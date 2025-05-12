#include "t3/atomic.h"
#include "t3/core/log.h"
#include "t3/containers/pool.h"

#if OS_CAPS(CORE_ATOMIC)

// indicates whether transient atomic ops will be pre-allocated with a hal implementation, and
// retain it even after being used. otherwise, transient ops are 'dynamic' and
// an implementation will be allocated on demand, and disposed after each use
#define STATIC_TRANSIENT_OPS 0
#define DYNAMIC_TRANSIENT_OPS (!STATIC_TRANSIENT_OPS)

#define MIN_TRANSIENT_OPS 2
#define MAX_TRANSIENT_OPS 8
#define ATOMIC_OP_WAIT_TIMEOUT_DEF_TICKS TICKS_MAX

static code_t __atomic_op_init(atomic_op_t *op, atomic_op_flags_t flags);

static component_log_t __atomic_ops_log = {0};
static pool_t __transient_ops_pool = {0};
static atomic_op_t __transient_ops[MIN_TRANSIENT_OPS] = {0};
static unsigned char __transient_op_index = 0;
static idgen_t __atomic_op_idgen = { .__next_id = 1 };

__attribute__((weak))
id32_t hal_atomic_op_assign_id(atomic_op_t *op) {
    return idgen_next(&__atomic_op_idgen);
}

static initialization_status_t __atomic_initialize_status = INITIALIZATION_STATUS_UNINITIALIZED;

bool __atomic_ops_initialized() {
    return __atomic_initialize_status == INITIALIZATION_STATUS_INITIALIZED;
}

void __init_atomic_ops() {
    if (__atomic_initialize_status != INITIALIZATION_STATUS_UNINITIALIZED) return;
    __atomic_initialize_status = INITIALIZATION_STATUS_INITIALIZING;
    
    pool_config_t pool_args = POOL_CONFIG();
    debug_name_set(&pool_args, "transient_ops_pool");
    pool_args.auto_expand = MAX_TRANSIENT_OPS > MIN_TRANSIENT_OPS;
    pool_args.init_capacity = MIN_TRANSIENT_OPS;
    pool_args.max_capacity = MAX_TRANSIENT_OPS;
    pool_args.item_init.prealloc = true;
    pool_args.preserve_returned_values = true;
    pool_args.item_type.datatype = DATATYPE_OBJECT;
    pool_args.item_type.size_hint = sizeof(atomic_op_t);
    // pool_args.log = &__atomic_ops_log;
    // log_config_t log_cfg = LOG_CONFIG();
    // log_cfg.get_tag = __atomic_op_get_tag;
    // pool_args.log_config = &log_cfg;
    pool_init(&__transient_ops_pool, &pool_args);

#if STATIC_TRANSIENT_OPS
    // pre-allocate transient ops with a hal implementation that they will retain
    iterator_t itr;
    container_get_iterator(&__transient_ops_pool.base, &itr, ITERATOR_TARGET_ITEM_VALUE, ITERATOR_DIR_FORWARD);
    while (iterator_next(&itr) != NULL) {
        atomic_op_t *op = (atomic_op_t *)itr.current;
        __atomic_op_init(op, ATOMIC_OP_FLAG_TRANSIENT);
    }
#endif
    __atomic_initialize_status = INITIALIZATION_STATUS_INITIALIZED;
}

// STARTUP_TASK(__init_atomic_ops, SET_PRIORITY(PRIORITY_MAX, -1), NULL);

static void __atomic_op_reset(atomic_op_t *self) {
    self->id = 0;
    self->impl = NULL;
    self->start = 0;
    self->wait_timeout = 0;
    self->flags = ATOMIC_OP_FLAG_NONE;
}

bool atomic_op_is_initialized(atomic_op_t *self) {
    return self->impl != NULL && self->id != 0;
}

static code_t __atomic_op_init(atomic_op_t *op, atomic_op_flags_t flags) {
    if (atomic_op_is_initialized(op)) {
        return error(CODE_INVALID_STATE, "atomic_op_t already initialized");
    }
    
    __atomic_op_reset(op);
    op->flags = flags;
    try_fail(hal_atomic_op_init(op));
    if (op->id == 0) {
        op->id = hal_atomic_op_assign_id(op);
    }
    if (op->id == 0) {
        op->id = idgen_next(&__atomic_op_idgen);
    }
    
    return CODE_SUCCESS;
}

atomic_op_t *atomic_op_create() {
    atomic_op_t *op = mem->alloc(sizeof(atomic_op_t));
    atomic_op_init(op);
    return op;
}

code_t atomic_op_init(atomic_op_t *self) {
    return __atomic_op_init(self, ATOMIC_OP_FLAG_ASSIGNED);
}

code_t atomic_op_begin(atomic_op_t *self) {
    return atomic_op_begin_timeout(self, ATOMIC_OP_WAIT_TIMEOUT_DEF_TICKS);
}

code_t atomic_op_begin_timeout(atomic_op_t *self, ticks_t wait_timeout) {
    if (atomic_op_is_active(self)) {
        return error(CODE_INVALID_ACTION, "atomic_op is already active, must call atomic_op_end first");
    }

    code_t result = hal_atomic_op_begin(self);
    set_flags(self->flags, ATOMIC_OP_FLAG_ACTIVE, !FAILURE);
    if (atomic_op_is_active(self)) {
        self->start = hal_get_ticks();
    }
    return result;
}

/*  transient atomic_op_t objects are used for short-lived operations that are not expected to be re-entrant
    they are stored in a static array and are not disposed of when the operation ends */
atomic_op_t *atomic_transient_begin() {
    return atomic_transient_begin_timout(ATOMIC_OP_WAIT_TIMEOUT_DEF_TICKS);
}

atomic_op_t *atomic_transient_begin_timout(ticks_t wait_timeout) {
    atomic_op_t *op = pool_take(&__transient_ops_pool);
    if (op == NULL) {
        error(CODE_RESOURCE_UNAVAILABLE, "transient_ops_pool is exhausted");
        return NULL;
    }

#if DYNAMIC_TRANSIENT_OPS
    // dynamic transient ops are not pre-allocated, so we need to initialize them
    uint8_t tries = 0;
    while (op->impl != NULL) {
        error(CODE_INVALID_STATE, "transient atomic op just came from pool but is already initialized");
        atomic_op_dispose(op);
        op = pool_take(&__transient_ops_pool);
        tries++;

        if (tries > MAX_TRANSIENT_OPS) {
            error(CODE_RESOURCE_UNAVAILABLE, "transient_ops_pool is exhausted");
            return NULL;
        }
    }
    __atomic_op_init(op, ATOMIC_OP_FLAG_TRANSIENT | ATOMIC_OP_FLAG_ASSIGNED);
#else
    // __atomic_op_reset(op);
    // op->flags |= ATOMIC_OP_FLAG_ASSIGNED;
#endif

    if (atomic_op_begin_timeout(op, wait_timeout) >= CODE_SUCCESS) {
        set_flags(op->flags, ATOMIC_OP_FLAG_ASSIGNED, true);
        return op;
    } else {
        pool_return(&__transient_ops_pool, op);
        return NULL;
    }
}

static code_t __atomic_op_end(atomic_op_t *self) {
    set_flags(self->flags, ATOMIC_OP_FLAG_ACTIVE, false);
    return hal_atomic_op_end(self);
}

code_t atomic_transient_end(atomic_op_t *self) {
    code_t result = __atomic_op_end(self);
    set_flags(self->flags, ATOMIC_OP_FLAG_ASSIGNED, false);

#if DYNAMIC_TRANSIENT_OPS
    atomic_op_dispose(self);
#endif

    return result;
}

code_t atomic_op_end(atomic_op_t *self) {
    if (has_flags(self->flags, ATOMIC_OP_FLAG_TRANSIENT)) {
        warn("transient atomic operations should call atomic_transient_end");
        return atomic_transient_end(self);
    } else {
        return __atomic_op_end(self);
    }
}

bool atomic_op_is_active(atomic_op_t *self) {
    return self->flags & ATOMIC_OP_FLAG_ACTIVE;
}

bool atomic_op_is_transient(atomic_op_t *self) {
    return self->flags & ATOMIC_OP_FLAG_TRANSIENT;
}

void atomic_op_dispose(atomic_op_t *self) {
#if STATIC_TRANSIENT_OPS
    if (atomic_op_is_transient(self)) {
        error(CODE_INVALID_ACTION, "static transient atomic ops can not be disposed. call atomic_transient_end instead.")
        atomic_transient_end(self);
        return;
    }
#endif
    
    code_t result = CODE_SUCCESS;
    if (atomic_op_is_active(self)) {
        warn("atomic_op_dispose called wile op is still active");
        if (atomic_op_is_transient(self)) {
            result = atomic_transient_end(self);
        } else {
            result = atomic_op_end(self);
        }
    }

    if (FAILURE) {

    }

    set_flags(self->flags, ATOMIC_OP_FLAG_ASSIGNED, false);

    hal_atomic_op_dispose(self);

#if DYNAMIC_TRANSIENT_OPS
    __atomic_op_reset(self);
    pool_return(&__transient_ops_pool, self);
#endif
    // transients should be returned to the pool inside of atomic_transient_end instead of here
    // since if
    // if (self->flags & ATOMIC_OP_FLAG_TRANSIENT) {
    //     for (int i = 0; i < 4; i++) {
    //         if (&__transient_ops[i] == self) {
    //             return;
    //         }
    //     }
    //     // if we get here, we need to free the memory, or make the transient list dynamic so we can expand it
    // }
    // mem->free(self);
}


#else

#endif