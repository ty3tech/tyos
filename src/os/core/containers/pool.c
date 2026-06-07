#include "t3/containers/pool.h"
#include "t3/math.h"
#include "t3/core/log.h"


#define MIN_POOL_CAPACITY 4
#define POOL_ITEM_SIZE sizeof(container_item_t)

static void *__pool_iterator_next(iterator_t *itr) {
    // Loop til we've hit end of entries array.
    pool_t *self = itr->container;
    container_size_t i = (container_size_t)itr->state;
    container_item_t *item = NULL;

    if (itr->dir == ITERATOR_DIR_FORWARD) {
        while (i < self->count) {
            if ((pool_is_item_taken(self, container_get_value(&self->base, i)) && itr->item_type == ITERATOR_ITEM_TYPE_INACTIVE) ||
                (!pool_is_item_taken(self, container_get_value(&self->base, i)) && itr->item_type == ITERATOR_ITEM_TYPE_ACTIVE)) {
                i++;
            } else {
                itr->state = (ptr_t)(i + 1);
                item = container_get_item(&self->base, i);
                break;
            }
        }
    } else if (itr->dir == ITERATOR_DIR_REVERSE) {
        while (i > 0) {
            if ((pool_is_item_taken(self, container_get_value(&self->base, i)) && itr->item_type == ITERATOR_ITEM_TYPE_INACTIVE) ||
                (!pool_is_item_taken(self, container_get_value(&self->base, i)) && itr->item_type == ITERATOR_ITEM_TYPE_ACTIVE)) {
                i--;
            } else {
                itr->state = (ptr_t)i;
                item = container_get_item(&self->base, i);
                break;
            }
        }
    } else {
        error(CODE_INVALID_ARGS, "unsupported iterator direction %d", itr->dir);
    }

    if (item != NULL) {
        if (itr->target == ITERATOR_TARGET_CONTAINER_ITEM) {
            return item;
        } else if (itr->target == ITERATOR_TARGET_ITEM_INDEX) {
            return (ptr_t)i;
        } else if (itr->target == ITERATOR_TARGET_ITEM_VALUE) {
            return item->value;
        }
    } else {
        return iterator_end(itr);
    }
}

static code_t __pool_get_iterator(container_t *container, iterator_t *itr, iterator_target_t target, iterator_item_type_t item_type, iterator_dir_t dir) {
    pool_t *self = container->impl;
    iterator_init(itr, container->impl, __pool_iterator_next, target, item_type, dir);
    if (dir == ITERATOR_DIR_FORWARD) {
        itr->state = (ptr_t)0;
    } else if (dir == ITERATOR_DIR_REVERSE) {
        itr->state = (ptr_t)(self->base.capacity - 1);
    } else {
        return error(CODE_INVALID_ARGS, "unsupported iterator direction %d", dir);
    }
    return CODE_SUCCESS;
}

static code_t __pool_remove_item(container_t *container, void *item) {
    pool_t *self = (pool_t*)container->impl;
    for (int i = 0; i < self->base.capacity; i++) {
        container_item_t *pool_item = container_get_item(&self->base, i);
        if (pool_item != NULL && pool_item->value != NULL) {
            if (datatype_compare(container->item_type.datatype, item, pool_item->value) == 0) {
                if (has_flags(pool_item->flags, POOL_ITEM_FLAG_ALLOCD)) {
                    pool_return(self, pool_item->value);
                } else {
                    container_item_reset(pool_item);
                }
                return CODE_SUCCESS;
            }
        }
    }
    return CODE_NOT_FOUND;
}

code_t pool_init(pool_t *self, pool_config_t *args) {
    if (args == NULL) {
        args = &POOL_CONFIG();
    }
    
    args->init_capacity = maxu32(args->init_capacity, MIN_POOL_CAPACITY);

    container_config_t base_args = CONTAINER_CONFIG();
#ifdef DEBUG
    MEMCCPY_FROM(args->mem, base_args.debug_name, args->debug_name, 0, sizeof(debug_name_t));
#endif
    base_args.item_init = args->item_init;
    base_args.item_type = args->item_type;
    base_args.init_capacity = args->init_capacity;
    base_args.max_capacity = args->max_capacity;
    base_args.container_type = CONTAINER_TYPE_POOL;
    base_args.auto_expand = args->auto_expand;
    base_args.item_size = POOL_ITEM_SIZE;
    base_args.mem = args->mem;
    base_args.impl = self;
    base_args.get_iterator = __pool_get_iterator;
    base_args.remove_item = __pool_remove_item;
#if OS_CAPS(CORE_LOG)
    base_args.log = args->log;
    base_args.log_config = args->log_config;
#endif
    
    try_fail(container_init(&self->base, &base_args));
    self->count = args->init_capacity;

    if (args->preserve_returned_values) {
        set_flags(self->base.flags, POOL_FLAG_PRESERVE, true);
    }

    if (self->base.capacity < args->init_capacity) {
        return error(CODE_ALLOC_FAIL, "failed to init pool. requested capacity %u, but got %u",
            args->init_capacity, self->base.capacity);
    }

    return CODE_SUCCESS;
}

void pool_reset(pool_t *self) {
    for (container_size_tr i = 0; i < self->base.capacity; i++) {
        container_item_t *item = container_get_item(&self->base, i);
        container_item_reset(item);
    }
}

bool pool_is_empty(pool_t *self) {
    return self->count == self->base.capacity;
}

bool pool_is_full(pool_t *self) {
    return self->count == 0;
}

bool pool_is_item_taken(pool_t *self, void *item) {
    for (container_size_tr i = 0; i < self->base.capacity; i++) {
        container_item_t *pool_item = container_get_item(&self->base, i);
        if (pool_item->value == item) {
            return has_flags(pool_item->flags, POOL_ITEM_FLAG_ALLOCD);
        }
    }
    return false;
}

void *pool_take(pool_t *self) {
    for (container_size_tr i = 0; i < self->base.capacity; i++) {
        container_item_t *item = container_get_item(&self->base, i);
        if (!has_flags(item->flags, POOL_ITEM_FLAG_ALLOCD)) {
            if (item->value == NULL && has_flags(self->base.flags, CONTAINER_FLAG_PREALLOC)) {
                container_error(CODE_INVALID_STATE, "%s: item %p is not allocated but prealloc flag is set", debug_name_get(&self->base), item);
                item->value = self->base.mem->alloc0(self->base.item_size);
            }
            set_flags(item->flags, POOL_ITEM_FLAG_ALLOCD, true);
            self->count--;
            container_debug("pool_take: taking item %p with value %p, count=%u", item, item->value, self->count);
            return item->value;
        }
    }

    if (has_flags(self->base.flags, CONTAINER_FLAG_AUTO_EXPAND)) {
        container_info("%s: expanding pool from %u to %u", debug_name_get(&self->base), 
            self->base.capacity, self->base.capacity * 2);

        container_size_t next = self->base.capacity;
        if_try(container_expand(&self->base, maxu32(MIN_POOL_CAPACITY, self->base.capacity))) {
            self->count += (self->base.capacity - next);
            container_item_t *item = container_get_item(&self->base, next);
            if (!has_flags(item->flags, POOL_ITEM_FLAG_ALLOCD)) {
                set_flags(item->flags, POOL_ITEM_FLAG_ALLOCD, true);
                self->count--;
                container_debug("pool_take: taking item %p with value %p, count=%u", item, item->value, self->count);
                return item->value;
            } else {
                container_error(CODE_INVALID_STATE, "%s: expanded pool item %p is already allocated", debug_name_get(&self->base), item);
            }
        }
    } else {
        container_warn("%s: pool is exhausted", debug_name_get(&self->base));
    }

    return NULL;
}


bool pool_try_return(pool_t *self, void *value) {
    if (value == NULL) {
        container_error(CODE_INVALID_ARGS, "pool_return: value is NULL");
        return false;
    }

    for (container_size_tr i = 0; i < self->base.capacity; i++) {
        container_item_t *item = container_get_item(&self->base, i);
        if (datatype_compare(self->base.item_type.datatype, item->value, value) == 0) {
            if (has_flags(item->flags, POOL_ITEM_FLAG_ALLOCD)) {
                set_flags(item->flags, POOL_ITEM_FLAG_ALLOCD, false);
                self->count++;
                container_debug("pool_return: item %p with value %p successfully returned, count=%u", item, value, self->count);
            } else {
                container_warn("pool_return: item %p with value %p already returned", item, value);
            }

            if (!has_flags(item->flags, POOL_ITEM_FLAG_PRESERVE) && 
                !has_flags(self->base.flags, POOL_FLAG_PRESERVE)) {
                if (has_flags(item->flags, CONTAINER_ITEM_FLAG_PREALLOCD)) {
                    self->base.mem->try_free(item->value);
                }
                item->value = NULL;
            }
            return true;
        }
    }

    return false;
}

bool pool_return(pool_t *self, void *value) {
    if (!pool_try_return(self, value)) {
        container_error(CODE_INVALID_ARGS, "pool_return: failed to return value %p", value);
        return false;
    } else {
        return true;
    }
}