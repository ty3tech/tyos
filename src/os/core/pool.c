#include "t3/containers/pool.h"
#include "t3/math.h"


void pool_init(pool_t *self, container_size_tr init_size, bool auto_expand) {
    container_init(&self->base, sizeof(container_item_t), auto_expand);
    self->base.capacity = init_size;
    self->base.items = talloc(sizeof(container_item_t) * init_size);
    
    for (container_size_tr i = 0; i < init_size; i++) {
        container_item_t *item = &self->base.items[i];
        container_item_init(item, self, NULL);
    }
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
            set_flags(self->base.flags, POOL_ITEM_FLAG_ALLOCD, true);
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
                container_item_init(item, self, NULL);
            }

            return self->base.items[prev_size].value;
        }
    }

    return NULL;
}

bool pool_return(pool_t *self, void *value) {
    for (container_size_tr i = 0; i < self->base.capacity; i++) {
        container_item_t *item = &self->base.items[i];
        if (item->value == value) {
            container_item_reset(item);
            return true;
        }
    }
    return false;
}