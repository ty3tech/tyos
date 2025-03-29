#include "t3/shared/hash.h"
#include "t3/lib/hashit/hashit.h"


// static int __key_compare_by_ref(void *a, void *b) {
//     if (a == b) {
//         return 0;
//     } else if (a == NULL) {
//         return -1;
//     } else if (b == NULL) {
//         return 1;
//     } else {
//         return (unsigned int*)a - (unsigned int*)b;
//     }
// }

// static int __key_compare_by_val(void *a, void *b) {
//     return *(unsigned int*)a - *(unsigned int*)b;
// }


// hashtable_key_comparer_t hash_key_compare_by_ref = &__key_compare_by_ref;
// hashtable_key_comparer_t hash_key_compare_by_val = &__key_compare_by_val;
// hashtable_key_comparer_t hash_key_default_compare = &__key_compare_by_ref;



bool hashtable_is_initialized(hashtable_t *self) {
    if (self == NULL || self->impl == NULL || !hashit_is_initialized(self->impl)) {
        return false;
    } else {
        return true;
    }
}

void hashtable_reset(hashtable_t *self) {
    self->impl = NULL;
    self->count = 0;
}

hashtable_t *hashtable_create(uint32_t sizehint, size_t keysize, uint32_t(*hfunc)(), 
    hashtable_key_comparer_t cfunc, unsigned int flags) {
    hashtable_t *self = mem->alloc(sizeof(hashtable_t));
    self->impl = NULL;
    hashtable_init(self, sizehint, keysize, hfunc, cfunc, flags);
    return self;
}

code_t hashtable_init(hashtable_t *self, uint32_t sizehint, size_t keysize, 
    uint32_t(*hfunc)(), int(*cfunc)(void *, void *), unsigned int flags) {
    if (flags == 0) {
        flags = CHAIN_H;
    }
    if (cfunc == NULL) {
        cfunc = hash_key_default_compare;
    }
        
    if (self->impl == NULL) {
        self->impl = hashit_create(sizehint, keysize, hfunc, cfunc, flags);
    } else if (!hashtable_is_initialized(self)) {
        hashit_init(self->impl, sizehint, keysize, hfunc, cfunc, flags);
    }

    self->count = 0;

    return CODE_SUCCESS;
}
    
int hashtable_insert(hashtable_t *self, void *key, void *data) {
    if (key == NULL) {
        return CODE_NULL_REF;
    }
    int result = hashit_insert(self->impl, key, data);
    if (result == 0) {
        self->count++;
    }
    return result;
}

int hashtable_delete(hashtable_t *self, void *key) {
    int result = hashit_delete(self->impl, key);
    if (result == 0) {
        self->count--;
    }
    return result;
}

int hashtable_replace(hashtable_t *self, void *key, void *newvalue) {
    return hashit_replace(self->impl, key, newvalue);
}

void *hashtable_get(hashtable_t *self, void *key) {
    return hashit_lookup(self->impl, key);
}

bool hashtable_contains_key(hashtable_t *self, void *key) {
    return hashit_contains_key(self->impl, key);
}

bool hashtable_try_get(hashtable_t *self, void *key, void **value) {
    // TODO: based on err_on_miss config?
    *value = hashit_lookup(self->impl, key);
    return *value != NULL;
}

// TODO: change these int returns to code_t and translate
int hashtable_dispose(hashtable_t *self) {
    int result = hashit_destroy(self->impl);
    hashtable_reset(self);
    return result;
}

int hashtable_clear(hashtable_t *self, bool free_keys, bool free_values, bool free_hashtable) {
    if (self == NULL) {
        return CODE_NULL_REF;
    }

    if (self->count > 0) {
        void **keys = hashit_getkeys(self->impl);

        if (keys != NULL) {
            for (len_t i = 0; i < self->count; i++) {
                void *key = keys[i];
                if (key != NULL) {
                    void *value = hashtable_get(self, key);

                    hashit_delete(self->impl, key);

                    if (free_keys) {
                        mem->free(key);
                    } 
                    if (free_values && value != NULL) {
                        mem->free(value);
                    }
                }
            }
        }
    }

    if (free_hashtable) {
        return hashtable_dispose(self);
    } else {
        self->count = 0;
        return CODE_SUCCESS;
    }
}

void **hashtable_keys(hashtable_t *self, len_t *out_count) {
    *out_count = hashtable_count(self);
    return hashit_getkeys(self->impl);
}

void **hashtable_values(hashtable_t *self, len_t *out_count) {
    *out_count = hashtable_count(self);
    return hashit_getvalues(self->impl);
}

// void *__enm_next_value(enumerator_t *self) {
//     // TODO: Implement this
//     if (self->current == NULL) {

//     }
//     return NULL;
// }

// enumerator_t *hashtable_enumerate(hashtable_t *self) {
//     // TODO: Implement this
//     enumerator_t *enm = mem->alloc(sizeof(enumerator_t));
//     enm->current = NULL;
//     return enm;
// }

len_t hashtable_size(hashtable_t *self) {
    return hashit_tablesize(self->impl);
}

len_t hashtable_count(hashtable_t *self) {
    return hashit_size(self->impl);
}
