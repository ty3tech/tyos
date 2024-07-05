#include "t3/shared/hash.h"


static int __key_compare_by_ref(void *a, void *b) {
    if (a == b) {
        return 0;
    } else if (a == NULL) {
        return -1;
    } else if (b == NULL) {
        return 1;
    } else {
        return (unsigned int*)a - (unsigned int*)b;
    }
}

static int __key_compare_by_val(void *a, void *b) {
    return *(unsigned int*)a - *(unsigned int*)b;
}


hashtable_key_comparer_t hash_key_compare_by_ref = &__key_compare_by_ref;
hashtable_key_comparer_t hash_key_compare_by_val = &__key_compare_by_val;
hashtable_key_comparer_t hash_key_default_compare = &__key_compare_by_ref;



static hashtable_config_t __def_config = {0};

void hashtable_config_init(hashtable_config_t *self) {
    self->key_type = HASHTABLE_KEY_PTR;
    self->key_strategy = HASHTABLE_KEY_STRATEGY_LINEAR_PROBE;
    self->key_comparer = NULL;
    self->key_hasher = HASHTABLE_DEF_HASH_FN;
    self->impl_flags = HASHTABLE_DEF_FLAGS;
    self->mem = &mem;
    self->flags = HASHTABLE_FLAG_NONE;
    self->size_hint = 0;
}

hashtable_config_t hashtable_config_default() {
    // we should be able to just return the same instance every time
    // since we copy the values in hashtable_init
    hashtable_config_t config = {0};
    hashtable_config_init(&config);
    return config;
}