#include "t3/containers/core.h"
#include "t3/math.h"

void container_init(container_t *self, mlen_t item_size, bool auto_expand) {
    self->item_size = item_size;
    self->capacity = 0;
    self->flags = 0;
    self->items = NULL;
    if (self->mem == NULL) {
        self->mem = &mem;
    }

    set_flags(self->flags, CONTAINER_FLAG_AUTO_EXPAND, auto_expand);
}

bool container_is_initialized(container_t *self) {
    // TODO: better check here? maybe an explicit flag?
    return self->item_size > 0;
}

void container_item_reset(container_item_t *item) {
    item->value = NULL;
    item->flags = 0;
}

void container_item_init(container_item_t *item, void *container, void *value) {
    container_item_reset(item);
    item->container = container;
    item->value = value;
}

bool container_expand(container_t *self, volatile container_size_tr new_size) {
    if (self->capacity == 0 || has_flags(self->flags, CONTAINER_FLAG_AUTO_EXPAND)) {
        container_size_tr prev_size = self->capacity;
        if (new_size == 0) {
            new_size = prev_size * 2;
        }

        new_size = clampu32(new_size, 0, MAX_INT_VALUE(self->item_size));
        void *new_items = self->mem->realloc(self->items, self->item_size *  new_size);

        if (new_items != NULL) {
            self->items = new_items;
            self->capacity = new_size;
            for (container_size_tr i = prev_size; i < new_size; i++) {
                container_item_init(self->items + (i * self->item_size), self, NULL);
            }
            return true;
        }
        // if (try_realloc((void **)&self->items, self->item_size * new_size)) {
        //     self->count = new_size;
        //     for (container_size_tr i = prev_size; i < new_size; i++) {
        //         container_item_init(self->items + (i * self->item_size), self, NULL);
        //     }
        //     return true;
        // }
    }
    return false;
}

void container_dispose(container_t *self) {
    if (self->items != NULL) {
        // for (container_size_tr i = 0; i < self->capacity; i++) {
        //     container_item_reset(self->items + (i * self->item_size));
        // }
        self->mem->free(self->items);
        self->items = NULL;
    }
    self->capacity = 0;
}