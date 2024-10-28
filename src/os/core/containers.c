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

code_t container_expand(container_t *self, container_size_tr add_capacity) {
    if (self->capacity == 0 || has_flags(self->flags, CONTAINER_FLAG_AUTO_EXPAND)) {
        if (add_capacity == 0) {
            add_capacity = self->capacity * 2;
        }

        validate(add_capacity > 0);

        return container_resize(self, self->capacity + add_capacity);
    } else {
        return CODE_READ_ONLY;
    }
}

// returns true if the operation was successful and the size of the items storage changed.
code_t container_resize(container_t *self, container_size_tr new_capacity) {
    container_size_tr prev_capacity = self->capacity;

    debug("resizing container to %u", new_capacity);

    if (new_capacity == 0) {
        if (self->items != NULL) {
            mem.free(self->items);
            self->items = NULL;
            return CODE_SUCCESS;
        } else {
            return CODE_NO_DATA;
        }
    } else if (new_capacity > prev_capacity) {
        mlen_t max = MAX_TYPE_VALUE(self->item_size);
        debug("max=%i", max);
        new_capacity = clampu32(new_capacity, 0, max);
// #if OS_CAPS(CORE_MATH)
//         new_capacity = clampu32(new_capacity, 0, max);
// #else
//         new_capacity = new_capacity > max ? max : new_capacity;
//         new_capacity = new_capacity < 0 ? 0 : new_capacity;
// #endif
        void *new_items = self->mem->realloc(self->items, self->item_size * new_capacity);

        if (new_items != NULL) {
            self->items = new_items;
            self->capacity = new_capacity;
            for (container_size_tr i = prev_capacity; i < new_capacity; i++) {
                container_item_init(self->items + (i * self->item_size), self, NULL);
            }
            return CODE_SUCCESS;
        } else {
            return CODE_ALLOC_FAIL;
        }
    } else if (new_capacity < prev_capacity) {
        // trim the end?
        void *new_items = self->mem->realloc(self->items, self->item_size * new_capacity);

        mem.cpy(new_items, self->items, new_capacity * self->item_size);
        mem.free(self->items);
        self->items = new_items;

        return CODE_SUCCESS;
    }

    return CODE_OPERATION_FAIL;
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