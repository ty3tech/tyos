#include "t3/shared/hash.h"


bool hashtable_is_initialized(hashtable_t *self) {
    if (self->impl == NULL || !hashit_is_initialized(self->impl)) {
        return false;
    } else {
        return true;
    }
}


hashtable_t *hashtable_create(uint32_t sizehint, size_t keysize, uint32_t(*hfunc)(), 
    int(*cfunc)(void *, void *), unsigned int flags) {
    hashtable_t *self = talloc(sizeof(hashtable_t));
    hashtable_init(self, sizehint, keysize, hfunc, cfunc, flags);
    return self;
}

code_t hashtable_init(hashtable_t *self, uint32_t sizehint, size_t keysize, 
    uint32_t(*hfunc)(), int(*cfunc)(void *, void *), unsigned int flags) {
    if (self->impl == NULL) {
        self->impl = hashit_create(sizehint, keysize, hfunc, cfunc, flags);
    } else if (!hashtable_is_initialized(self)) {
        hashit_init(self->impl, sizehint, keysize, hfunc, cfunc, flags);
    }

    self->count = 0;

    return CODE_SUCCESS;
}
    
int hashtable_insert(hashtable_t *self, void *key, void *data) {
    return hashit_insert(self->impl, key, data);
}

int hashtable_remove(hashtable_t *self, void *key) {
    return hashit_delete(self->impl, key);
}

int hashtable_replace(hashtable_t *self, void *key, void *newvalue) {
    return hashit_replace(self->impl, key, newvalue);
}

void *hashtable_get(hashtable_t *self, void *key) {
    return hashit_lookup(self->impl, key);
}

int hashtable_dispose(hashtable_t *self) {
    return hashit_destroy(self->impl);
}

void **hashtable_keys(hashtable_t *self) {
    return hashit_getkeys(self->impl);
}

void **hashtable_values(hashtable_t *self) {
    return hashit_getvalues(self->impl);
}

void *__enm_next_value(enumerator_t *self) {
    if (self->current == NULL) {

    }
    return hashit_enm_next(self->current);
}

enumerator_t *hashtable_enumerate(hashtable_t *self) {
    // TODO: Implement this
    enumerator_t *enm = talloc(sizeof(enumerator_t));
    enm->current = NULL;
    return hashit_enumerate(self->impl);
}

size_t hashtable_size(hashtable_t *self) {
    return hashit_tablesize(self->impl);
}

size_t hashtable_len(hashtable_t *self) {
    return hashit_size(self->impl);
}
