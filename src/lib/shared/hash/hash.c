#include "t3/shared/hash.h"


struct shash_t {
	/* Common fields for all hash tables types */
	size_t tsize;                  /* Table size */
	size_t ksize;                  /* Key size is fixed at creation time */
	size_t nelems;                 /* Number of elements in the hash table */
	struct hash_ops *h_ops;
	uint32_t (*hash_fn)(unsigned char *, unsigned long);
	int (*compare_fn)(void *, void *);
	union {
		struct elem **chtable;     /* Chain hash (ch) */
		struct oaelem *oatable;    /* Open Address hash (oa) */
		struct ov *ov;             /* Hash with overflow area (ov) */
	} cm;                          /* Data for the various collision methods */
};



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
    } else if (self->impl->ksize == 0 || self->impl->h_ops == NULL || 
        self->impl->hash_fn == NULL || self->impl->compare_fn == NULL) {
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

size_t hashtable_size(hashtable_t *self) {
    return hashit_tablesize(self->impl);
}

size_t hashtable_len(hashtable_t *self) {
    return hashit_size(self->impl);
}
