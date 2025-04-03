#include "t3/core.h"
#include "t3/containers/linq.h"
#include "t3/containers/arraylist.h"




static code_t __arraylist_get_iterator(enumerable_i *target, iterator_t *itr, iterator_dir_t dir) {
    arraylist_t *self = (arraylist_t*)target->base.impl;
    if (self->base.get_iterator != NULL) {
        return self->base.get_iterator(&self->base, itr, dir);
    }
    return error(CODE_UNIMPLEMENTED, "arraylist_get_iterator: not implemented");
}

