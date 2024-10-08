#include "t3/containers/core.h"


static ptr_t __iterator_end_token;

bool iterator_next(iterator_t *self) {
    if (self->current == __iterator_end_token) {
        return false;
    }

    self->current = self->next(self);

    return self->current != __iterator_end_token;
}

void *iterator_end(iterator_t *self) {
    self->current = __iterator_end_token;
    return __iterator_end_token;
}