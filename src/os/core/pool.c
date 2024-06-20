#include "t3/containers/pool.h"
#include "t3/math.h"


void pool_init(pool_t *self, container_size_tr init_size) {
    self->base.count = init_size;
    self->items = talloc(sizeof(container_item_t) * init_size);

    for (container_size_tr i = 0; i < init_size; i++) {
        container_item_t *item = &self->items[i];
        container_item_init(item, self, NULL);
    }
}

void pool_reset(pool_t *self) {
    for (container_size_tr i = 0; i < self->base.count; i++) {
        container_item_t *item = &self->items[i];
        container_item_reset(item);
    }
}

void *pool_take(pool_t *self) {
    for (container_size_tr i = 0; i < self->base.count; i++) {
        container_item_t *item = &self->items[i];
        if (!(item->flags & POOL_ITEM_FLAG_ALLOCD)) {
            item->flags |= POOL_ITEM_FLAG_ALLOCD;
            return item->value;
        }
    }

    if (has_flag(self->base.flags, POOL_ITEM_FLAG_AUTO_EXPAND)) {
        container_size_tr prev_size = self->base.count;
        container_size_tr new_size = clampu32(prev_size * 2, 0, max_value(sizeof(container_size_tr)));
        if (try_realloc(&self->items, sizeof(container_item_t) * new_size)) {
            self->base.count = new_size;
            for (container_size_tr i = prev_size; i < new_size; i++) {
                container_item_t *item = &self->items[i];
                container_item_init(item, self, NULL);
            }

            return self->items[prev_size].value;
        }
    }

    return NULL;
}

bool pool_return(pool_t *self, void *value) {
    for (container_size_tr i = 0; i < self->base.count; i++) {
        container_item_t *item = &self->items[i];
        if (item->value == value) {
            container_item_reset(item);
            return true;
        }
    }
    return false;
}