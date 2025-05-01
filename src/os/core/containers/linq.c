#include "t3/core.h"
#include "t3/containers/linq.h"
#include "t3/containers/arraylist.h"




static code_t __arraylist_get_iterator(enumerable_i *enm, iterator_t *itr, iterator_target_t target, iterator_dir_t dir) {
    arraylist_t *self = (arraylist_t*)enm->base.impl;
    if (self->base.get_iterator != NULL) {
        return self->base.get_iterator(&self->base, itr, target, dir);
    }
    return error(CODE_UNIMPLEMENTED, "arraylist_get_iterator: not implemented");
}

