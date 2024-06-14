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