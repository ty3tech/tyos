#include "t3/containers/pool.h"
#include "t3/math.h"


#define MIN_POOL_CAPACITY 4
#define POOL_ITEM_SIZE sizeof(container_item_t)


code_t pool_init(pool_t *self, pool_create_args_t *args) {
    args->init_capacity = maxu32(args->init_capacity, MIN_POOL_CAPACITY);
    self->item_type = args->item_type;

    if (args->preserve_returned_values) {
        set_flags(self->base.flags, POOL_FLAG_PRESERVE, true);
    }

    container_create_args_t base_args = CONTAINER_CREATE_ARGS_DEF();
    base_args.debug_name = args->debug_name;
    base_args.item_init = args->item_init;
    base_args.item_type = args->item_type;
    base_args.init_capacity = args->init_capacity;
    base_args.container_type = CONTAINER_TYPE_POOL;
    base_args.auto_expand = args->auto_expand;
    base_args.item_size = POOL_ITEM_SIZE;
    base_args.mem = args->mem;
    
    int result = container_init(&self->base, &base_args);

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
            return item->value;
        }
    }

    if (has_flags(self->base.flags, CONTAINER_FLAG_AUTO_EXPAND)) {
        container_size_tr prev_size = self->base.capacity;
        container_size_tr new_size = clampu32(prev_size * 2, 0, MAX_TYPE_VALUE(container_size_tr));
        if (try_realloc((void**)&self->base.items, sizeof(container_item_t) * new_size)) {
            self->base.capacity = new_size;
            for (container_size_tr i = prev_size; i < new_size; i++) {
                container_item_t *item = &self->base.items[i];
                container_item_init(item, &self->base, NULL);
            }

            return self->base.items[prev_size].value;
        }
    }

    return NULL;
}

bool pool_return(pool_t *self, void *value) {
    if (value == NULL) {
        error(CODE_INVALID_ARGS, "pool_return: value is NULL");
        return false;
    }

    for (container_size_tr i = 0; i < self->base.capacity; i++) {
        container_item_t *item = &self->base.items[i];
        if (datatype_compare(self->item_type.datatype, item->value, value) == 0) {
            if (has_flags(item->flags, POOL_ITEM_FLAG_ALLOCD)) {
                set_flags(item->flags, POOL_ITEM_FLAG_ALLOCD, false);
                debug("pool_return: item %p with value %p successfully returned", item, value);
            } else {
                warn("pool_return: item %p with value %p already returned", item, value);
            }

            if (!has_flags(item->flags, POOL_ITEM_FLAG_PRESERVE) && 
                !has_flags(self->base.flags, POOL_FLAG_PRESERVE)) {
                item->value = NULL;
            }
            return true;
        }
    }
    return false;
}
