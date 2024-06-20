#include "t3/containers/core.h"


void container_item_reset(container_item_t *item) {
    item->value = NULL;
    item->flags = 0;
}

void container_item_init(container_item_t *item, void *container, void *value) {
    container_item_reset(item);
    item->container = container;
    item->value = value;
}
