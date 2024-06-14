#pragma once


#ifndef HASHTABLE_HASH_SIZE
#define HASHTABLE_HASH_SIZE unsigned long
#endif

typedef enum {
    HASHTABLE_KEY_INTEGER,
    HASHTABLE_KEY_STRING,
    HASHTABLE_KEY_POINTER,
    HASHTABLE_KEY_CUSTOM // TODO: custom delegates to get key bytes?
} hashtable_key_type_t;


typedef int(*hashtable_key_comparer_t)(void *a, void *b);
typedef HASHTABLE_HASH_SIZE(*hashtable_key_hasher_t)(void *key);

extern hashtable_key_comparer_t hash_key_compare_by_ref;
extern hashtable_key_comparer_t hash_key_compare_by_val;
extern hashtable_key_comparer_t hash_key_default_compare;


typedef struct {
    // TODO: should type and size be necessary? size is only used for integer keys now,
    // can we use a union and assume 32bit if integer is set? or if size is set assume integer?
    hashtable_key_type_t key_type;
    unsigned int key_size;
    hashtable_key_comparer_t key_comparer;
    hashtable_key_hasher_t key_hasher;
    unsigned int impl_flags;
    unsigned int size_hint;
} hashtable_config_t;