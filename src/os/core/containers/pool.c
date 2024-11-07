#include "t3/containers/pool.h"
#include "t3/math.h"


void pool_init(pool_t *self, container_size_tr init_size, bool auto_expand) {
    container_init(&self->base, CONTAINER_TYPE_POOL, sizeof(container_item_t), auto_expand);

    if (init_size > 0) {
        container_resize(&self->base, init_size);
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
                container_item_init(item, &self->base, NULL);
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
            if (has_flags(item->flags, POOL_ITEM_FLAG_ALLOCD)) {
                set_flags(item->flags, POOL_ITEM_FLAG_ALLOCD, false);
            } else {
                warn("pool_return: item already returned");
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

int pool_prealloc_all(pool_t *self, len_t item_size) {
    return pool_prealloc(self, item_size, self->base.capacity);
}

int pool_prealloc(pool_t *self, len_t item_size, len_t item_count) {
    if (item_size <= 0 || item_count <= 0) {
        return 0;
    }

    int i = 0;
    int c = 0;
    container_item_t *item = NULL;

    while (i < self->base.capacity && c < item_count) {
        item = &self->base.items[i];
        if (item == NULL) {
            break;
        } else if (item->value == NULL) {
            item->value = mem.alloc0(item_size);
            c++;
        }

        i++;
    }

    return c * item_size;
}