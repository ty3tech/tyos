#include "t3/core/atomic.h"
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
static pool_t __locks_pool = {0};
static idgen_t __atomic_op_idgen = { .__next_id = 1 };

#if STATIC_TRANSIENT_OPS
static atomic_op_t __transient_ops[MAX_TRANSIENT_OPS] = {0};
#endif

WEAK id32_t hal_atomic_op_assign_id(atomic_op_t *op) {
    return idgen_next(&__atomic_op_idgen);
}

static initialization_status_t __atomic_initialize_status = INITIALIZATION_STATUS_UNINITIALIZED;

bool __atomic_ops_initialized() {
    return __atomic_initialize_status == INITIALIZATION_STATUS_INITIALIZED;
}

void __init_atomic_ops() {
    if (__atomic_initialize_status != INITIALIZATION_STATUS_UNINITIALIZED) return;
    __atomic_initialize_status = INITIALIZATION_STATUS_INITIALIZING;

#if CFG_CORE_ATOMIC_OPS_POOLING_ENABLED
    {
        pool_config_t pool_args = POOL_CONFIG();
        debug_name_set(&pool_args, "transient_ops_pool");
#if STATIC_TRANSIENT_OPS
        pool_args.auto_expand = false;
        pool_args.init_capacity = MAX_TRANSIENT_OPS;
        pool_args.max_capacity = MAX_TRANSIENT_OPS;
        pool_args.item_init.values = (void **)__transient_ops;
#else
        pool_args.auto_expand = MAX_TRANSIENT_OPS > MIN_TRANSIENT_OPS;
        pool_args.init_capacity = MIN_TRANSIENT_OPS;
        pool_args.max_capacity = MAX_TRANSIENT_OPS;
        pool_args.item_init.prealloc = true;
#endif
        pool_args.preserve_returned_values = true;
        pool_args.item_type.datatype = DATATYPE_OBJECT;
        pool_args.item_type.size_hint = sizeof(atomic_op_t);
        // pool_args.log = &__atomic_ops_log;
        // log_config_t log_cfg = LOG_CONFIG();
        // log_cfg.get_tag = __atomic_op_get_tag;
        // pool_args.log_config = &log_cfg;
        pool_init(&__transient_ops_pool, &pool_args);
    }
#endif

#if CFG_CORE_ATOMIC_LOCKS_POOLING_ENABLED
    {
        pool_config_t pool_args = POOL_CONFIG();
        debug_name_set(&pool_args, "locks_pool");
        pool_args.auto_expand = true;
        pool_args.item_init.prealloc = true;
        pool_args.preserve_returned_values = true;
        pool_args.item_type.datatype = DATATYPE_OBJECT;
        pool_args.item_type.size_hint = sizeof(lock_t);

        pool_init(&__locks_pool, &pool_args);
    }
#endif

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
    self->id = ID_INVALID;
    self->impl = NULL;
    self->start = 0;
    self->wait_timeout = 0;
    self->flags = ATOMIC_OP_FLAG_NONE;
}

bool atomic_op_is_initialized(atomic_op_t *self) {
    return self->impl != NULL && self->id != ID_INVALID;
}

static code_t __atomic_op_init(atomic_op_t *op, atomic_op_flags_t flags) {
    if (atomic_op_is_initialized(op)) {
        return error(CODE_INVALID_STATE, "atomic_op_t already initialized");
    }
    
    __atomic_op_reset(op);
    op->flags = flags;

    if (op->id == ID_INVALID) {
        op->id = hal_atomic_op_assign_id(op);
    }
    if (op->id == ID_INVALID) {
        op->id = idgen_next(&__atomic_op_idgen);
    }

    try_fail(hal_atomic_op_init(op));
    
    return CODE_SUCCESS;
}

atomic_op_t *atomic_op_create() {
    atomic_op_t *op = mem->alloc(sizeof(atomic_op_t));
    atomic_op_init(op);
    return op;
}

static code_t __atomic_op_begin(atomic_op_t *self, ticks_t wait_timeout) {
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


code_t atomic_op_init(atomic_op_t *self) {
    return __atomic_op_init(self, ATOMIC_OP_FLAG_ASSIGNED);
}

code_t atomic_op_begin(atomic_op_t *self) {
    set_flags(self->flags, ATOMIC_OP_FLAG_DISABLE_IRQ, true);
    return __atomic_op_begin(self, ATOMIC_OP_WAIT_TIMEOUT_DEF_TICKS);
}

code_t atomic_op_begin_timeout(atomic_op_t *self, ticks_t wait_timeout) {
    set_flags(self->flags, ATOMIC_OP_FLAG_DISABLE_IRQ, true);
    return __atomic_op_begin(self, wait_timeout);
}

code_t atomic_op_begin_unsafe(atomic_op_t *self) {
    set_flags(self->flags, ATOMIC_OP_FLAG_DISABLE_IRQ, false);
    return __atomic_op_begin(self, ATOMIC_OP_WAIT_TIMEOUT_DEF_TICKS);
}

code_t atomic_op_begin_unsafe_timeout(atomic_op_t *self, ticks_t wait_timeout) {
    set_flags(self->flags, ATOMIC_OP_FLAG_DISABLE_IRQ, false);
    return __atomic_op_begin(self, wait_timeout);
}

/*  transient atomic_op_t objects are used for short-lived operations that are not expected to be re-entrant
    they are stored in a static array and are not disposed of when the operation ends */

static atomic_op_t *__atomic_transient_begin(atomic_op_flags_t flags, ticks_t wait_timeout) {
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
    __atomic_op_init(op, flags | ATOMIC_OP_FLAG_TRANSIENT);
#else
    // __atomic_op_reset(op);
    // op->flags |= ATOMIC_OP_FLAG_ASSIGNED;
#endif

    if (__atomic_op_begin(op, wait_timeout) >= CODE_SUCCESS) {
        set_flags(op->flags, ATOMIC_OP_FLAG_ASSIGNED, true);
        return op;
    } else {
        pool_return(&__transient_ops_pool, op);
        return NULL;
    }
}
    
atomic_op_t *atomic_transient_begin() {
    return __atomic_transient_begin(ATOMIC_OP_FLAG_DISABLE_IRQ, ATOMIC_OP_WAIT_TIMEOUT_DEF_TICKS);
}

atomic_op_t *atomic_transient_begin_timeout(ticks_t wait_timeout) {
    return __atomic_transient_begin(ATOMIC_OP_FLAG_DISABLE_IRQ, wait_timeout);
}

atomic_op_t *atomic_transient_begin_unsafe() {
    return __atomic_transient_begin(ATOMIC_OP_FLAG_NONE, ATOMIC_OP_WAIT_TIMEOUT_DEF_TICKS);
}


atomic_op_t *atomic_transient_begin_unsafe_timeout(ticks_t wait_timeout) {
    return __atomic_transient_begin(ATOMIC_OP_FLAG_NONE, wait_timeout);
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



static code_t __lock_verify_owner(lock_t *self, ptr_t requesting_owner) {
    if (self->owner == NULL && requesting_owner != NULL) {
        // TODO: should we fail here? or claim the lock for the requesting owner? claiming the lock for the requesting owner would make it easier to use nullable locks, but it could also lead to accidental claims if the caller is not careful. for now, we'll just fail and require the caller to explicitly claim the lock before using it.
        return error(CODE_INVALID_STATE, "lock owner is not set");
    }
    if (self->owner != requesting_owner) {
        return error(CODE_ACCESS_DENIED, "lock owner is different from the provided owner: %p != %p", self->owner, requesting_owner);
    }
    return CODE_SUCCESS;
}

// TODO: should this be public?
static code_t __lock_claim(lock_t *self, ptr_t owner) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(owner != NULL, CODE_NULL_REF);
    
    if (self->owner != NULL) {
        if (self->owner == owner) {
            // if the lock is already initialized with the same owner, we can just return
            warn("lock_init: lock is already initialized with the same owner, returning CODE_PARTIAL_SUCCESS");
            return CODE_PARTIAL_SUCCESS;
        } else {
            return error(CODE_INVALID_STATE, "lock_init: lock is already initialized with a different owner: %p != %p", self->owner, owner);
        }
    }
    
    self->owner = owner;

    return CODE_SUCCESS;
}

lock_t *lock_create(ptr_t owner) {
    lock_t *lock = NULL;
    bool allocd = false;
#if CFG_CORE_ATOMIC_LOCKS_POOLING_ENABLED
    lock = pool_take(&__locks_pool);
    if (lock == NULL) {
        // TODO: fallback to dynamic allocation if pool is exhausted?
        error(CODE_RESOURCE_UNAVAILABLE, "locks_pool is exhausted");
        return NULL;
    }
#endif

    if (lock == NULL) {
        lock = MALLOC(sizeof(lock_t));
        if (lock == NULL) {
            error(CODE_ALLOC_FAIL, "lock_create: failed to allocate memory for lock");
            return NULL;
        }
        allocd = true;
    }

    if_not_try(lock_initialize(lock, owner)) {
        if (allocd) {
            FREE(lock);
        } else {
            pool_return(&__locks_pool, lock);
        }
        return NULL;
    }

    return lock;
}

code_t lock_initialize(lock_t *self, ptr_t owner) {
    validatec(self != NULL, CODE_NULL_REF);
    
    lock_reset(self, NULL);
    
    return __lock_claim(self, owner);
}

code_t lock_copy(lock_t *dest, lock_t *src, ptr_t owner, bool deep_copy) {
    validatec(dest != NULL, CODE_NULL_REF);
    validatec(src != NULL, CODE_NULL_REF);

    if (dest == src) {
        return CODE_NO_CHANGE; // nothing to copy
    }

    try_fail(__lock_verify_owner(dest, owner));

    dest->type = src->type;
    dest->scope = src->scope;
    dest->timeout = src->timeout;
    if (deep_copy) {
        dest->owner = src->owner;
        dest->op = src->op; 
        dest->impl = src->impl; 
    }

    return CODE_SUCCESS;
}

code_t lock_reset(lock_t *self, ptr_t owner) {
    if (self->op != NULL || self->owner != NULL) {
        return error(CODE_INVALID_STATE, "lock_reset: lock is still in use, cannot reset. call dispose to free up resources.");
    } 
    
    try_fail(__lock_verify_owner(self, owner));

    self->type = LOCK_TYPE_NONE;
    self->scope = LOCK_SCOPE_NONE;
    self->timeout = 0;
    self->op = NULL;
    self->impl = NULL;
}

bool lock_config_is_valid(lock_config_t *self) {
    if (self == NULL) return false;
    if (self->type == LOCK_TYPE_NONE || self->scope == LOCK_SCOPE_NONE) return false;
    return true;
}

code_t lock_configure(lock_t *self, ptr_t owner, lock_config_t *config, atomic_op_t **global_op) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(owner != NULL, CODE_NULL_REF);

    if (config == NULL) {
        config = &LOCK_CONFIG();
    }

    if (!lock_config_is_valid(config)) {
        return error(CODE_INVALID_ARGS, "lock_configure: invalid lock config");
    }

    if (self->owner == NULL) {
        try_fail(__lock_claim(self, owner));
    } else {
        try_fail(__lock_verify_owner(self, owner));
    }

    self->type = config->type;
    self->scope = config->scope;
    self->timeout = config->timeout;

    if (self->scope == LOCK_SCOPE_LOCAL && self->op == NULL) {
        self->op = atomic_op_create();
        if (self->op == NULL) {
            return error(CODE_ALLOC_FAIL, "hashtable_init: failed to create local lock");
        }
    } else if (self->scope == LOCK_SCOPE_GLOBAL) {
        if (global_op == NULL) {
            return error(CODE_INVALID_ARGS, "hashtable_init: global_op is NULL");
        }

        if (*global_op == NULL) {
            *global_op = atomic_op_create();
            if (*global_op == NULL) {
                return error(CODE_ALLOC_FAIL, "hashtable_init: failed to create global lock");
            } else {
                self->op = *global_op;
            }
        }
    }

    return CODE_SUCCESS;
}

code_t lock_acquire(lock_t *self, ptr_t requester) {
    if (self == NULL) {
        // don't throw an error to make it easier to use nullable locks
        return CODE_UNHANDLED;
    }

    if (self->scope == LOCK_SCOPE_NONE || self->type == LOCK_TYPE_NONE) {
        return CODE_SUCCESS;
    }
    
    try_fail(__lock_verify_owner(self, requester));

    // TODO: other types of locks
    
    // since we use a hashtable to track allocations, we might reach here before atomic ops are initialized
    // so we need to check if they are initialized before using them, only during startup
    if (__atomic_ops_initialized()) {
        if (self->op == NULL) {
            if (self->scope == LOCK_SCOPE_TRANSIENT) {
                self->op = atomic_transient_begin();

                if (self->op != NULL) {
                    if (atomic_op_is_active(self->op)) {
                        return CODE_SUCCESS;
                    } else {
                        atomic_transient_end(self->op);
                        self->op = NULL;
                        return error(CODE_NULL_REF, "failed to activate atomic op");
                    }
                } else {
                    return error(CODE_NULL_REF, "failed to create transient atomic op");
                }
            } else {
                return error(CODE_NULL_REF, "hashtable_lock: lock is NULL but lock_scope is set to %i", self->scope);
            }
        } else {
            if (self->timeout > 0) {
                return atomic_op_begin_timeout(self->op, self->timeout);
            } else {
                return atomic_op_begin(self->op);
            }
        }
    }
    
    return CODE_UNHANDLED;
}

code_t lock_release(lock_t *self, ptr_t owner) {
    if (self == NULL) {
        // don't throw an error to make it easier to use nullable locks
        return CODE_UNHANDLED;
    }

    try_fail(__lock_verify_owner(self, owner));

    // TODO: other types of locks

    if (__atomic_ops_initialized()) {
        if (self->op != NULL) {
            if (atomic_op_is_transient(self->op)) {
                code_t result = atomic_transient_end(self->op);
                self->op = NULL;
                return result;
            } else {
                return atomic_op_end(self->op);
            }
        }
    }

    return CODE_UNHANDLED;
}

void lock_dispose(lock_t *self, ptr_t owner) {
    if (self == NULL) return;

    if_not_try(__lock_verify_owner(self, owner)) {
        return;
    }

    if (self->op != NULL) {
        atomic_op_dispose(self->op);
        self->op = NULL;
    }

    self->owner = NULL;

    lock_reset(self, NULL);
}


#endif