#include "t3/containers/arraylist.h"
#include "t3/core.h"
#include "t3/math.h"



#define MIN_ARRAYLIST_CAPACITY 4
#define ARRAYLIST_ITEM_SIZE sizeof(container_item_t)


arraylist_t *arraylist_create(arraylist_create_args_t *args) {
    if (args->mem == NULL) {
        args->mem = &mem;
    }
    arraylist_t *list = (arraylist_t*)args->mem->alloc(sizeof(arraylist_t));
    if (list == NULL) {
        return NULL;
    }
    code_t result = arraylist_init(list, args);
    if (result != CODE_SUCCESS) {
        args->mem->free(list);
        return NULL;
    }
    return list;
}

code_t arraylist_init(arraylist_t *self, arraylist_create_args_t *args) {
    self->datatype = args->item_type.datatype;

    container_create_args_t base_args = CONTAINER_CREATE_ARGS_DEF();
    memccpy(base_args.debug_name, args->debug_name, 0, sizeof(debug_name_t));
    base_args.init_capacity = maxu32(args->init_capacity, MIN_ARRAYLIST_CAPACITY);
    base_args.item_type = args->item_type;
    base_args.item_init = args->item_init;
    base_args.auto_expand = true;
    base_args.item_size = ARRAYLIST_ITEM_SIZE;
    base_args.mem = args->mem;
    base_args.container_type = CONTAINER_TYPE_ARRAYLIST;
    
    int result = container_init(&self->base, &base_args);

    if (result >= 0) {
        self->count = result;
    } else if (base_args.init_capacity > 0) {
        self->count = 0;
        return error(result, "%s: failed to init array", debug_name_get(&self->base));
    }

    return CODE_SUCCESS;
}

bool arraylist_contains_value(arraylist_t *list, void *value) {
    for (container_size_tr i = 0; i < list->count; i++) {
        if (datatype_compare(list->datatype, list->base.items + (i * list->base.item_size), value) == 0) {
            return true;
        }
    }
    return false;
}

container_size_tr arraylist_remove_all(arraylist_t *list, void *value) {
    container_size_tr removed = 0;
    for (long i = list->count; i >= 0; i--) {
        if (datatype_compare(list->datatype, list->base.items[i].value, value) == 0) {
            // Shift elements to the left to fill the gap
            for (container_size_tr j = i; j < list->count - 1; j++) {
                list->base.items[j] = list->base.items[j + 1];
            }
            list->count--;
            i++; // Revisit the same index after shifting elements
            removed++;
        }
    }
    return removed;
}

code_t arraylist_add(arraylist_t *list, void *value) {
    if (list->count >= list->base.capacity) {
        validate(has_flags(list->base.flags, CONTAINER_FLAG_AUTO_EXPAND));

        container_resize(&list->base, list->base.capacity < MIN_ARRAYLIST_CAPACITY ? 
            (MIN_ARRAYLIST_CAPACITY - list->base.capacity) : list->base.capacity * 2);
    }

    list->base.items[list->count++].value = value;
    debug("%s: item inserted at index %u, new count: %u", debug_name_get(&list->base), list->count - 1, list->count);
    return CODE_SUCCESS;
}

void *arraylist_remove(arraylist_t *list, container_size_tr index) {
    if (index >= list->count) {
        return NULL;
    }
    void *value = list->base.items[index].value;
    
    // Shift elements to the left to fill the gap
    if (list->count > 1) {
        for (container_size_tr i = index; i < list->count - 1; i++) {
            list->base.items[i] = list->base.items[i + 1];
        }
    } else {
        list->base.items[index].value = NULL;
    }
    list->count--;
    return value;
}

void *arraylist_get(arraylist_t *list, container_size_tr index) {
    if (index >= list->count) {
        return NULL;
    }
    return list->base.items[index].value;
}

index_t arraylist_index_of(arraylist_t *list, void *value) {
    for (container_size_tr i = 0; i < list->count; i++) {
        if (datatype_compare(list->datatype, list->base.items[i].value, value) == 0) {
            return i;
        }
    }
    return INDEX_NOT_FOUND;
}

void arraylist_foreach(arraylist_t *list, void (*callback)(void *_value, index_t _index, void *_args), void *args) {
    for (container_size_tr i = 0; i < list->count; i++) {
        callback(list->base.items[i].value, i, args);
    }
}

void arraylist_dispose(arraylist_t *list) {
    container_dispose(&list->base);
}
