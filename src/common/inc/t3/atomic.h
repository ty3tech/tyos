#pragma once



#include "t3_common.h"



#if OS_CAPS(CORE_ATOMIC)

typedef unsigned char atomic_op_flags_t;

#define ATOMIC_OP_FLAG_NONE 0x00
#define ATOMIC_OP_FLAG_ACTIVE 0x01
#define ATOMIC_OP_FLAG_TRANSIENT 0x02
#define ATOMIC_OP_FLAG_ASSIGNED 0x04
#define ATOMIC_OP_FLAG_DISABLE_IRQ 0x08

typedef enum {
    LOCK_TYPE_NONE,
    LOCK_TYPE_SIMPLE,
    LOCK_TYPE_SPINLOCK,
    LOCK_TYPE_MUTEX,
    LOCK_TYPE_SEMAPHORE,
    LOCK_TYPE_CRITICAL_SECTION,
    LOCK_TYPE_CUSTOM,
} lock_type_t;

typedef enum {
    // no mutex/locking when logging
    LOCK_SCOPE_NONE,
    // use a singleton mutex that is shared by other components
    LOCK_SCOPE_GLOBAL,
    // create and retain a persistent mutex that is used every time
    LOCK_SCOPE_LOCAL,
    // try to use a transient atomic op each time if any are available
    LOCK_SCOPE_TRANSIENT,
    // use custom locking logic that is provided by the caller
    LOCK_SCOPE_CUSTOM,
} lock_scope_t;

typedef struct {
    debug_name()
    ticks_t start;
    id32_t id;
    atomic_op_flags_t flags;
    ticks_t wait_timeout;
    impl_t impl;
} atomic_op_t;

// TODO: document difference between atomic_ops and locks, and the use cases for each.
typedef struct {
    lock_type_t type;
    lock_scope_t scope;
    ticks_t timeout;
    atomic_op_t *op;
    impl_t impl;
    ptr_t owner;
} lock_t;

typedef struct {
    lock_type_t type;
    lock_scope_t scope;
    ticks_t timeout;
} lock_config_t;

#define LOCK_CONFIG_DEFAULTS \
    .type = LOCK_TYPE_NONE, \
    .scope = LOCK_SCOPE_NONE, \
    .timeout = 0
#define LOCK_CONFIG(...) CONFIG(lock_config_t, LOCK_CONFIG_DEFAULTS OPT_VARGS(__VA_ARGS__))
#define LOCK_CONFIG_INC(...) .lock = LOCK_CONFIG(OPT_VARGS(__VA_ARGS__)),


#else


#define LOCK_CONFIG_DEFAULTS 
#define LOCK_CONFIG(...) 
#define LOCK_CONFIG_INC(...) 


#endif