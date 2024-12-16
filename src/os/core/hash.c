#include "t3/hash.h"
#include <string.h>


/********* Common functions and vars *********/

#define HASH_MAX_KEY_SIZE 64

static len_t __hash_value_size(void *value, len_t value_size) {
    if (value_size == 0) {
        value_size = strnlen(value, HASH_MAX_KEY_SIZE);
        // warn("__hash_value_len: value_size is 0, treating as string of length %i", value_size);
    }
    if (value_size == 0) {
        // warn("__hash_value_len: value_size is 0, defaulting to 4 byte");
        value_size = 4;
    }
    return value_size;
}

static len_t __hash_data_size(void *data, datatype_t datatype, len_t size_hint) {
    return datatype_get_size(datatype, size_hint, data);
}





/********* Fowler–Noll–Vo hash function *********/
// https://en.wikipedia.org/wiki/Fowler–Noll–Vo_hash_function

#define FNV_OFFSET 14695981039346656037UL
#define FNV_PRIME 1099511628211UL

static hash_value_t __fnv_1_hash(hash_value_t hash, void *value) {
    hash *= FNV_PRIME;
    hash ^= (hash_value_t)(unsigned char)(*((char *)value));
    return hash;
}

static hash_value_t __fnv_1a_hash(hash_value_t hash, void *value) {
    hash ^= (hash_value_t)(unsigned char)(*((char *)value));
    hash *= FNV_PRIME;
    return hash;
}

static hash_value_t __hash_fnv(void *value, len_t value_size, hash_value_t(*fnv)(hash_value_t hash, void *value)) {
    value_size = __hash_value_size(value, value_size);
    hash_value_t hash = FNV_OFFSET;

    for (int i = 0; i < value_size; i++) {
        hash = fnv(hash, (char *)value + i);
    }
    
    return hash;
}

static hash_value_t hash_key_fnv_1(void *key, len_t key_size) {
    return __hash_fnv(key, key_size, __fnv_1_hash);
}

static hash_value_t hash_key_fnv_1a(void *key, len_t key_size) {
    return __hash_fnv(key, key_size, __fnv_1a_hash);
}

static hash_value_t hash_data_fnv_1(void *data, datatype_t datatype, len_t size_hint) {
    len_t data_size = datatype_get_size(datatype, size_hint, data);
    return __hash_fnv(data, data_size, __fnv_1_hash);
}

static hash_value_t hash_data_fnv_1a(void *data, datatype_t datatype, len_t size_hint) {
    len_t data_size = datatype_get_size(datatype, size_hint, data);
    return __hash_fnv(data, data_size, __fnv_1a_hash);
}




/********* Bob hash function *********/
// https://burtleburtle.net/bob/hash/

#define mix(a,b,c) \
{ \
    a -= b; a -= c; a ^= (c >> 13); \
    b -= c; b -= a; b ^= (a << 8); \
    c -= a; c -= b; c ^= (b >> 13); \
    a -= b; a -= c; a ^= (c >> 12);  \
    b -= c; b -= a; b ^= (a << 16); \
    c -= a; c -= b; c ^= (b >> 5); \
    a -= b; a -= c; a ^= (c >> 3);  \
    b -= c; b -= a; b ^= (a << 10); \
    c -= a; c -= b; c ^= (b >> 15); \
}

hash_value_t hash_key_bob(void *key, len_t key_len) {
    hash_value_t a,b,c;

    /* Set up the internal state */
    key_len = __hash_value_size(key, key_len);
    len_t len = key_len;

    a = b = c = 0x9e3779b9;  /* the golden ratio; an arbitrary value */

    const char *k = (const char *)key;

    /* Handle most of the key */
    while (len >= 12)
    {
        a += (k[0] +((unsigned long)k[1] << 8) +((unsigned long)k[2] << 16) +((unsigned long)k[3] << 24));
        b += (k[4] +((unsigned long)k[5] << 8) +((unsigned long)k[6] << 16) +((unsigned long)k[7] << 24));
        c += (k[8] +((unsigned long)k[9] << 8) +((unsigned long)k[10]<< 16)+((unsigned long)k[11] << 24));
        mix(a,b,c);
        k += 12; len -= 12;
    }

    /* Handle the last 11 bytes */
    c += key_len;
    switch(len)              /* all the case statements fall through */
    {
        case 11: c+=((unsigned long)k[10] << 24);
        case 10: c+=((unsigned long)k[9]  << 16);
        case 9 : c+=((unsigned long)k[8]  << 8);
        /* the first byte of c is reserved for the length */
        case 8 : b+=((unsigned long)k[7] << 24);
        case 7 : b+=((unsigned long)k[6] << 16);
        case 6 : b+=((unsigned long)k[5] << 8);
        case 5 : b+=k[4];
        case 4 : a+=((unsigned long)k[3] << 24);
        case 3 : a+=((unsigned long)k[2] << 16);
        case 2 : a+=((unsigned long)k[1] << 8);
        case 1 : a+=k[0];
    }
    mix(a,b,c);
    
    return c;
}

static hash_value_t hash_data_bob(void *data, datatype_t datatype, len_t size_hint) {
    return hash_key_bob(data, __hash_data_size(data, datatype, size_hint));
}




/********* One-at-a-time hash *********/

hash_value_t hash_key_oneatatime(void *key, len_t key_size) {
    hash_value_t hash=0;
    key_size = __hash_value_size(key, key_size);

    for (len_t i = 0; i < key_size; ++i) { 
        hash += *((uint8_t *)key + i);
        hash += (hash << 10);
        hash ^= (hash >> 6);
    }
    hash += (hash << 3);
    hash ^= (hash >> 11);
    hash += (hash << 15);
    
    return hash;
} 

static hash_value_t hash_data_oneatatime(void *data, datatype_t datatype, len_t size_hint) {
    return hash_key_oneatatime(data, __hash_data_size(data, datatype, size_hint));
}





/********* implementation singletons *********/

const hasher_t hashers[] = {
    {
        .function = HASH_FUNCTION_FNV_1,
        .hash_key = hash_key_fnv_1,
        .hash_data = hash_data_fnv_1,
    }, {
        .function = HASH_FUNCTION_FNV_1A,
        .hash_key = hash_key_fnv_1a,
        .hash_data = hash_data_fnv_1a,
    }, {
        .function = HASH_FUNCTION_BOB,
        .hash_key = hash_key_bob,
        .hash_data = hash_data_bob,
    }, {
        .function = HASH_FUNCTION_ONE_AT_A_TIME,
        .hash_key = hash_key_oneatatime,
        .hash_data = hash_data_oneatatime,
    }
};



const hasher_t *hasher_fnv_1 = &hashers[0];
const hasher_t *hasher_fnv_1a = &hashers[1];
const hasher_t *hasher_bob = &hashers[2];
const hasher_t *hasher_one_at_a_time = &hashers[3];
const hasher_t *def_hasher = &hashers[0];
