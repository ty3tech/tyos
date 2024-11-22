#include "t3/containers/pool.h"
#include "t3/math.h"
#include "t3/core/log.h"


#define MIN_POOL_CAPACITY 4
#define POOL_ITEM_SIZE sizeof(container_item_t)


code_t pool_init(pool_t *self, pool_create_args_t *args) {
    args->init_capacity = maxu32(args->init_capacity, MIN_POOL_CAPACITY);

    container_create_args_t base_args = CONTAINER_CREATE_ARGS_DEF();
    memccpy(base_args.debug_name, args->debug_name, 0, sizeof(debug_name_t));
    base_args.item_init = args->item_init;
    base_args.item_type = args->item_type;
    base_args.init_capacity = args->init_capacity;
    base_args.container_type = CONTAINER_TYPE_POOL;
    base_args.auto_expand = args->auto_expand;
    base_args.item_size = POOL_ITEM_SIZE;
    base_args.mem = args->mem;
    base_args.log_config = args->log_config;
    
    int result = container_init(&self->base, &base_args);
    self->count = args->init_capacity;

    if (args->preserve_returned_values) {
        set_flags(self->base.flags, POOL_FLAG_PRESERVE, true);
    }

    if (result < args->init_capacity) {
        return error(result, "failed to init pool");
    }

    return CODE_SUCCESS;
}

void pool_reset(pool_t *self) {
    for (container_size_tr i = 0; i < self->base.capacity; i++) {
        container_item_t *item = &self->base.items[i];
        container_item_reset(item);
    }
}

void *pool_take(pool_t *self) {
    for (container_size_tr i = 0; i < self->base.capacity; i++) {
        container_item_t *item = &self->base.items[i];
        if (!has_flags(item->flags, POOL_ITEM_FLAG_ALLOCD)) {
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
        if_try(container_expand(&self->base, self->base.capacity)) {
            self->count += (self->base.capacity - next);
            container_item_t *item = self->base.items[next].value;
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

bool pool_return(pool_t *self, void *value) {
    if (value == NULL) {
        container_error(CODE_INVALID_ARGS, "pool_return: value is NULL");
        return false;
    }

    for (container_size_tr i = 0; i < self->base.capacity; i++) {
        container_item_t *item = &self->base.items[i];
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

    container_error(CODE_INVALID_ARGS, "pool_return: value %p not found in pool", value);
    return false;
}
