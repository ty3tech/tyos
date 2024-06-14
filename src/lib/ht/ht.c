// https://github.com/benhoyt/ht

#include "t3/lib/ht/ht.h"

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

// Hash table entry (slot may be filled or empty).
typedef struct {
    void *key;  // key is NULL if this slot is empty
    void* value;
} ht_entry;

// Hash table structure: create with ht_create, free with ht_destroy.
struct ht {
    ht_entry* entries;  // hash slots
    size_t capacity;    // size of _entries array
    size_t length;      // number of items in hash table
    hashtable_config_t *config;
};

#define INITIAL_CAPACITY 16  // must not be zero

ht* ht_create(hashtable_config_t *config) {
    // Allocate space for hash table struct.
    ht* table = malloc(sizeof(ht));
    ht_init(table, config);
    return table;
}

ht* ht_init(ht* table, hashtable_config_t *config) {
    if (table == NULL) {
        return NULL;
    }
    table->length = 0;
    table->capacity = INITIAL_CAPACITY;
    table->config = config;

    if (config->key_type == HASHTABLE_KEY_INTEGER) {
        if (config->key_size == 0) {
            config->key_size = sizeof(int);
        }
    } else if (config->key_type == HASHTABLE_KEY_POINTER) {
        config->key_size = sizeof(__ptr_t);
    }

    // Allocate (zero'd) space for entry buckets.
    table->entries = calloc(table->capacity, sizeof(ht_entry));
    if (table->entries == NULL) {
        free(table); // error, free table before we return!
        return NULL;
    }
}

bool ht_is_initialized(ht* table) {
    return table != NULL && table->entries != NULL;
}

void ht_destroy(ht* table) {
    // First free allocated keys.
    for (size_t i = 0; i < table->capacity; i++) {
        free((void*)table->entries[i].key);
    }

    // Then free entries array and table itself.
    free(table->entries);
    free(table);
}

#define FNV_OFFSET 14695981039346656037UL
#define FNV_PRIME 1099511628211UL


// Return 64-bit FNV-1a hash for key (NUL-terminated). See description:
// https://en.wikipedia.org/wiki/Fowler–Noll–Vo_hash_function
static uint64_t hash_key(ht *table, void *key) {
    if (table->config->key_hasher == NULL) {
        uint64_t hash = FNV_OFFSET;
        if (table->config->key_type == HASHTABLE_KEY_STRING) {
            for (char *p = (char*)key; *p; p++) {
                hash ^= (uint64_t)(unsigned char)(*p);
                hash *= FNV_PRIME;
            }
        } else if (table->config->key_type == HASHTABLE_KEY_INTEGER) {
            void *p = key;
            for (int i = 0; i < table->config->key_size; i++, p++) {
                hash ^= (uint64_t)(unsigned char)(*(char *)p);
                hash *= FNV_PRIME;
            }
        } else if (table->config->key_type == HASHTABLE_KEY_POINTER) {
            void* p = &key;
            for (int i = 0; i < table->config->key_size; i++, p++) {
                hash ^= (uint64_t)(unsigned char)(*(char*)p);
                hash *= FNV_PRIME;
            }
        } else {
            errno = ENOTSUP;
            return 0;
        }

        return hash;
    } else {
        return table->config->key_hasher((void *)key);
    }
}

static int __key_compare(ht* table, void *a, void *b) {
    if (table->config->key_comparer != NULL) {
        return table->config->key_comparer((void *)a, (void *)b);
    } else {
        if (table->config->key_type == HASHTABLE_KEY_INTEGER) {
            return memcmp(a, b, table->config->key_size);
        } else if (table->config->key_type == HASHTABLE_KEY_POINTER) {
            return a - b;
            // unsigned int ptr_val = (unsigned int)b;
            // return memcmp(a, &ptr_val, sizeof(__ptr_t));
        } else {
            // default to string compare
            return strcmp(a, b);
        }
    }
}

void* ht_get(ht* table, void *key) {
    // AND hash with capacity-1 to ensure it's within entries array.
    uint64_t hash = hash_key(table, key);
    size_t index = (size_t)(hash & (uint64_t)(table->capacity - 1));

    // Loop till we find an empty entry.
    while (table->entries[index].key != NULL) {
        if (__key_compare(table, key, table->entries[index].key) == 0) {
            // Found key, return value.
            return table->entries[index].value;
        }
        // Key wasn't in this slot, move to next (linear probing).
        index++;
        if (index >= table->capacity) {
            // At end of entries array, wrap around.
            index = 0;
        }
    }
    return NULL;
}

bool ht_remove(ht* table, void *key) {
    ht_entry* entries = table->entries;
    uint64_t hash = hash_key(table, key);
    volatile size_t index = (size_t)(hash & (uint64_t)(table->capacity - 1));

    // Loop till we find an empty entry.
    bool found_entry = false;
    while (entries[index].key != NULL && index < table->capacity) {
        if (__key_compare(table, key, entries[index].key) == 0) {
            found_entry = true;    
            ht_entry *entry = &entries[index];
            if (entry->key != NULL) {
                if (table->config->key_type != HASHTABLE_KEY_POINTER) {
                    free((void*)entry->key);
                }
            }
            entry->key = NULL;
            entry->value = NULL;
            // free(entry);
            table->length--;
        }

        if (found_entry) {
            // shift the rest of the entries to the left
            // will leave us with an extra null entry at the end but that's ok
            // it will be used or cleaned up eventually
            entries[index].key = entries[index + 1].key;
            entries[index].value = entries[index + 1].value;
        }

        index += 1;
    }

    return found_entry;
}

bool ht_contains(ht* table, void *key) {
    ht_entry* entries = table->entries;
    uint64_t hash = hash_key(table, key);
    size_t index = (size_t)(hash & (uint64_t)(table->capacity - 1));

    while (entries[index].key != NULL) {
        if (__key_compare(table, key, entries[index].key) == 0) {
            return true;
        }
    }

    return false;
}

// Internal function to set an entry (without expanding table).
static void *ht_set_entry(ht *table, void *key, void* value, 
    ht_entry* entries, size_t capacity, bool allow_overwrite, size_t *plen) {
    

        
    // AND hash with capacity-1 to ensure it's within entries array.
    uint64_t hash = hash_key(table, key);
    size_t index = (size_t)(hash & (uint64_t)(capacity - 1));

    // Loop till we find an empty entry.
    while (entries[index].key != NULL) {
        if (__key_compare(table, key, entries[index].key) == 0) {
            // Found key (it already exists), update value.
            if (!allow_overwrite) {
                return NULL;
            }
            entries[index].value = value;
            return entries[index].key;
        }
        // Key wasn't in this slot, move to next (linear probing).
        index++;
        if (index >= capacity) {
            // At end of entries array, wrap around.
            index = 0;
        }
    }

    // Didn't find key, allocate+copy if needed, then insert it.
    if (table->config->key_type == HASHTABLE_KEY_STRING) {
        if (plen != NULL) { // indicates we are expanding the table
            key = strdup(key);
            if (key == NULL) {
                return NULL;
            }
        }
    } else if (table->config->key_type == HASHTABLE_KEY_INTEGER){
        if (table->config->key_size == 0) {
            table->config->key_size = sizeof(int);
        }
        void *new_key = malloc(table->config->key_size);
        // use the pointer value as the key
        memcpy(new_key, key, table->config->key_size);
        key = new_key;
    } else if (table->config->key_type == HASHTABLE_KEY_POINTER){
        // unsigned int ptr_val = (unsigned int)key;
        // unsigned int *new_key = malloc(sizeof(unsigned int));
        // new_key = NULL;
        // while (new_key != NULL);
        
        // *new_key = ptr_val;

        // while (*new_key != ptr_val);

        // // use the pointer addr as the key
        // // memcpy(new_key, key, sizeof(unsigned int));
        // key = new_key;
    } else {
        // TODO: custom key type?
        errno = ENOTSUP;
        return NULL;
    }
    
    entries[index].key = key;
    entries[index].value = value;

    if (plen != NULL) { // indicates we are expanding the table
        (*plen)++;
    }
    return key;
}


// Expand hash table to twice its current size. Return true on success,
// false if out of memory.
static bool ht_expand(ht* table) {
    // Allocate new entries array.
    size_t new_capacity = table->capacity * 2;
    if (new_capacity < table->capacity) {
        return false;  // overflow (capacity would be too big)
    }
    ht_entry* new_entries = calloc(new_capacity, sizeof(ht_entry));
    if (new_entries == NULL) {
        return false;
    }

    // Iterate entries, move all non-empty ones to new table's entries.
    for (size_t i = 0; i < table->capacity; i++) {
        ht_entry entry = table->entries[i];
        if (entry.key != NULL) {
            ht_set_entry(table, entry.key, entry.value, 
                new_entries, new_capacity, true, NULL);
        }
    }

    // Free old entries array and update this table's details.
    free(table->entries);
    table->entries = new_entries;
    table->capacity = new_capacity;
    return true;
}



// // Expand hash table to twice its current size. Return true on success,
// // false if out of memory.
// static bool ht_expand(ht* table) {
//     // Allocate new entries array.
//     size_t old_capacity = table->capacity;
//     size_t new_capacity = old_capacity * 2;
//     if (new_capacity < table->capacity) {
//         return false;  // overflow (capacity would be too big)
//     }
//     // ht_entry* new_entries = calloc(new_capacity, sizeof(ht_entry));
//     ht_entry* new_entries = realloc(table->entries, sizeof(ht_entry) * new_capacity);
//     if (new_entries == NULL) {
//         return false;
//     }

//     table->entries = new_entries;
//     table->entries = new_entries;
//     table->capacity = new_capacity;

//     memset(table->entries + old_capacity, 0, (new_capacity - old_capacity) * sizeof(ht_entry));

//     // // Iterate entries, move all non-empty ones to new table's entries.
//     // for (size_t i = 0; i < table->capacity; i++) {
//     //     ht_entry entry = table->entries[i];
//     //     if (entry.key != NULL) {
//     //         ht_set_entry(new_entries, new_capacity, entry.key,
//     //                      entry.value, NULL);
//     //     }
//     // }

//     // Free old entries array and update this table's details.
//     // free(table->entries);
    
//     return true;
// }

void *ht_set(ht* table, void *key, void* value) {
    // assert(value != NULL);
    // if (value == NULL) {
    //     return NULL;
    // }

    // If length will exceed half of current capacity, expand it.
    if (table->length >= table->capacity / 2) {
        if (!ht_expand(table)) {
            return NULL;
        }
    }
    
    // Set entry and update length.
    return ht_set_entry(table, key, value, table->entries, table->capacity, true, &table->length);
}

void *ht_insert(ht* table, void *key, void* value) {
    // If length will exceed half of current capacity, expand it.
    if (table->length >= table->capacity / 2) {
        if (!ht_expand(table)) {
            return NULL;
        }
    }

    char *result = ht_set_entry(table, key, value, table->entries, table->capacity, false, &table->length);

    if (result != NULL) {
        table->length++;
        return value;
    }
}

size_t ht_length(ht* table) {
    return table->length;
}

hti ht_iterator(ht* table) {
    hti it;
    it._table = table;
    it._index = 0;
    return it;
}

bool ht_next(hti* it) {
    // Loop till we've hit end of entries array.
    ht* table = it->_table;
    while (it->_index < table->capacity) {
        size_t i = it->_index;
        it->_index++;
        if (table->entries[i].key != NULL) {
            // Found next non-empty item, update iterator key and value.
            ht_entry entry = table->entries[i];
            it->key = entry.key;
            it->value = entry.value;
            return true;
        }
    }
    return false;
}


void **ht_get_keys(ht *table) {
    void **keys = malloc(sizeof(void *) * table->length);
    ht_entry* entries = table->entries;
    size_t entry_count = 0;
    size_t i = 0;

    while (i < table->capacity) {
        if (entries[i].key != NULL) {
            keys[entry_count++] = entries[i].key;
            if (entry_count >= table->length) {
                // mismatch between length and actual number of entries
                break;
            }
        }
        i++;
    }

    if (entry_count < table->length) {
        // mismatch between length and actual number of entries
        // resize the keys array to the actual number of entries
        keys = realloc(keys, sizeof(void *) * entry_count);
        table->length = entry_count;
    }

    return keys;
}

void **ht_get_values(ht *table) {
    void **values = malloc(sizeof(void *) * table->length);
    ht_entry* entries = table->entries;
    size_t entry_count = 0;
    size_t i = 0;

    while (i < table->capacity) {
        if (entries[i].key != NULL) {
            if (entry_count >= table->length) {
                // mismatch between length and actual number of entries
                values = realloc(values, sizeof(void *) * (table->length + 4));
                table->length += 4;
                break;
            }

            values[entry_count++] = entries[i].value;
        }
        i++;
    }

    if (entry_count < table->length) {
        // mismatch between length and actual number of entries
        // resize the keys array to the actual number of entries
        values = realloc(values, sizeof(void *) * entry_count);
        table->length = entry_count;
    }

    return values;
}


size_t ht_get_len(ht *ht) {
    return ht->length;
}

size_t ht_get_size(ht *ht) {
    return ht->capacity * sizeof(ht_entry);
}