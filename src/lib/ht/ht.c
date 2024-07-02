// https://github.com/benhoyt/ht

#include "t3/lib/ht/ht.h"

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

// Hash table entry (slot may be filled or empty).


// Hash table structure: create with ht_create, free with ht_destroy.


#define INITIAL_CAPACITY 16  // must not be zero

static bool __ht_expand(ht* table);



void ht_reset(ht *table) {
    table->config = NULL;
    table->entries = NULL;
    table->length = 0;
    table->capacity = 0;

}

ht* ht_create(hashtable_config_t *config) {
    // Allocate space for hash table struct.
    ht* table = config->mem->alloc(sizeof(ht));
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

    if (config->key_type == HASHTABLE_KEY_INT) {
        if (config->key_size == 0) {
            config->key_size = sizeof(int);
        }
    } else if (config->key_type == HASHTABLE_KEY_PTR) {
        config->key_size = sizeof(__ptr_t);
    }

    // Allocate (zero'd) space for entry buckets.
    table->entries = table->config->mem->alloc(sizeof(ht_entry) * table->capacity);
    if (table->entries == NULL) {
        table->config->mem->free(table); // error, free table before we return!
        return NULL;
    }

    memset(table->entries, 0, sizeof(ht_entry) * table->capacity);
}

bool ht_is_initialized(ht* table) {
    return table != NULL && table->entries != NULL;
}

void ht_destroy(ht* table) {
    // First free allocated keys.
    for (size_t i = 0; i < table->capacity; i++) {
        table->config->mem->free((void*)table->entries[i].key);
    }

    // Then free entries array and table itself.
    table->config->mem->free(table->entries);
    table->config->mem->free(table);
}

#define FNV_OFFSET 14695981039346656037UL
#define FNV_PRIME 1099511628211UL


// Return 64-bit FNV-1a hash for key (NUL-terminated). See description:
// https://en.wikipedia.org/wiki/Fowler–Noll–Vo_hash_function
static uint64_t hash_key(ht *table, void *key) {
    if (table->config->key_hasher == NULL) {
        uint64_t hash = FNV_OFFSET;
        if (table->config->key_type == HASHTABLE_KEY_STR) {
            for (char *p = (char*)key; *p; p++) {
                hash ^= (uint64_t)(unsigned char)(*p);
                hash *= FNV_PRIME;
            }
        } else if (table->config->key_type == HASHTABLE_KEY_INT) {
            void *p = key;
            for (int i = 0; i < table->config->key_size; i++, p++) {
                hash ^= (uint64_t)(unsigned char)(*(char *)p);
                hash *= FNV_PRIME;
            }
        } else if (table->config->key_type == HASHTABLE_KEY_PTR) {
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
        if (table->config->key_type == HASHTABLE_KEY_INT) {
            return memcmp(a, b, table->config->key_size);
        } else if (table->config->key_type == HASHTABLE_KEY_PTR) {
            return a - b;
            // unsigned int ptr_val = (unsigned int)b;
            // return memcmp(a, &ptr_val, sizeof(__ptr_t));
        } else {
            // default to string compare
            return strcmp(a, b);
        }
    }
}

static ht_entry *__ht_find_empty(ht *table, size_t index, size_t *out_index, ht_entry **out_prev) {
    if (table->config->key_strategy == HASHTABLE_KEY_STRATEGY_CHAINING) {
        ht_entry *entry = &table->entries[index];
        *out_prev = NULL;
        *out_index = index;
        while (entry != NULL) {
            if (entry->key == NULL) {
                return entry;
            }
            *out_prev = entry;
            entry = entry->next;
        }
    } else if (table->config->key_strategy == HASHTABLE_KEY_STRATEGY_LINEAR_PROBE) {
        *out_index = index;
        while (table->entries[*out_index].key != NULL) {
            (*out_index)++;

            if (*out_index == index) {
                // we've looped around and found no empty slots
                // table needs to be expanded
                *out_prev = NULL;
                return NULL;
            }
            if (*out_index >= table->capacity) {
                *out_index = 0;
            }
        }
        *out_prev = index > 0 ? &table->entries[index - 1] : &table->entries[table->capacity - 1];
        return &table->entries[index];
    } else {
        // TODO: ERROR
    }

    return NULL;
}

static ht_entry* __ht_find(ht* table, ht_entry* entries, size_t capacity, void *key, size_t *out_index) {
    // AND hash with capacity-1 to ensure it's within entries array.
    uint64_t hash = hash_key(table, key);
    size_t index = (size_t)(hash & (uint64_t)(capacity - 1));
    *out_index = index;

    if (table->config->key_strategy == HASHTABLE_KEY_STRATEGY_CHAINING) {
        ht_entry *entry = &entries[index];
        while (entry != NULL && entry->key != NULL) {
            if (__key_compare(table, key, entry->key) == 0) {
                return entry;
            }
            entry = entry->next;
        }
    } else if (table->config->key_strategy == HASHTABLE_KEY_STRATEGY_LINEAR_PROBE) {
        // Loop till we find an empty entry.
        size_t start = index;
        while (1) { //(entries[index].key != NULL) {
            if (__key_compare(table, key, entries[index].key) == 0) {
                // Found key, return value.
                *out_index = index;
                return &entries[index];
            }
            // Key wasn't in this slot, move to next (linear probing).
            index++;
            if (index >= capacity) {
                // At end of entries array, wrap around.
                index = 0;
            }

            if (index == start) {
                // we've looped around and found no empty slots
                // table needs to be expanded
                
                return NULL;
            }
        }
    } else {
        // TODO: ERROR
    }

    return NULL;
}

void* ht_get(ht* table, void *key) {
    ht_entry *entry = __ht_find(table, table->entries, table->capacity, key, NULL);

    if (entry != NULL) {
        return entry->value;
    } else {
        return NULL;
    }
}

bool ht_remove(ht* table, void *key) {
    size_t index;
    ht_entry *entry = __ht_find(table, table->entries, table->capacity, key, &index);
    if (entry != NULL) {
        if (entry->key != NULL) {
            if (table->config->key_type != HASHTABLE_KEY_PTR) {
                table->config->mem->free(entry->key);
            }
        }
        entry->key = NULL;
        entry->value = NULL;
        // table->config->mem->free(entry);
        table->length--;

        if (table->config->key_strategy == HASHTABLE_KEY_STRATEGY_CHAINING) {
            // shift the rest of the entries to the left
            ht_entry *prev = entry;
            ht_entry *next = entry->next;
            while (next != NULL && next->key != NULL) {
                prev->key = next->key;
                prev->value = next->value;
                prev->next = next->next;
                prev = next;
                next = next->next;
            }
            if (next != NULL) {
                // last entry in the chain, clear it
                next->key = NULL;
                next->value = NULL;
                next->next = NULL;
            }
        } else if (table->config->key_strategy == HASHTABLE_KEY_STRATEGY_LINEAR_PROBE) {
            // shift the rest of the entries to the left
            // will leave us with an extra null entry at the end but that's ok
            // it will be used or cleaned up eventually
            ht_entry* entries = table->entries;

            while (entries[index].key != NULL && index < table->capacity) {
                entries[index].key = entries[index + 1].key;
                entries[index].value = entries[index + 1].value;
                index += 1;
            }
        }
        
        return true;
    }

    return false;
}

bool ht_contains(ht* table, void *key) {
    return __ht_find(table, table->entries, table->capacity, key, NULL) != NULL;
}

// Internal function to set an entry (without expanding table).
static void *ht_set_entry(ht *table, void *key, void* value, 
    ht_entry* entries, size_t capacity, bool allow_overwrite, bool allow_insert, size_t *plen) {
    size_t index;
    // TODO::
    ht_entry *entry = __ht_find(table, entries, capacity, key, &index);

    if (entry != NULL) {
        if (!allow_overwrite) {
            return NULL;
        }
        entry->value = value;
        return entry->key;
    } else {
        if (!allow_insert) {
            return NULL;
        }
    }

    // Didn't find key, allocate+copy if needed, then insert it.
    if (table->config->key_type == HASHTABLE_KEY_STR) {
        if (plen != NULL) { // indicates we are expanding the table
            key = table->config->mem->strdup(key);
            if (key == NULL) {
                return NULL;
            }
        }
    } else if (table->config->key_type == HASHTABLE_KEY_INT){
        if (table->config->key_size == 0) {
            table->config->key_size = sizeof(int);
        }
        void *new_key = table->config->mem->alloc(table->config->key_size);
        // use the pointer value as the key
        memcpy(new_key, key, table->config->key_size);
        key = new_key;
    } else if (table->config->key_type == HASHTABLE_KEY_PTR){
        // unsigned int ptr_val = (unsigned int)key;
        // unsigned int *new_key = talloc(sizeof(unsigned int));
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

    if (index > capacity) {
        // we've got a bad index, or no index... re-hash key and try again
        uint64_t hash = hash_key(table, key);
        index = (size_t)(hash & (uint64_t)(capacity - 1));
    }

    size_t new_index;
    ht_entry *prev = NULL;
    ht_entry *empty = __ht_find_empty(table, index, &new_index, &prev);

    if (empty == NULL) {
        // table needs to be expanded
        if (table->config->key_strategy == HASHTABLE_KEY_STRATEGY_CHAINING) {
            if (prev == NULL) {
                fatal(CODE_ERROR, "creating orphaned entry");
            }
            // alloc new entry at end of chain
            empty = table->config->mem->alloc(sizeof(ht_entry));
            if (empty == NULL) {
                return NULL;
            }
            empty->key = key;
            empty->value = value;
            empty->next = NULL;
            if (prev != NULL) {
                prev->next = empty;
            } else {
                // TODO: ERROR we should never reach this state...
                entries[index] = *empty;
            }
        } else if (table->config->key_strategy == HASHTABLE_KEY_STRATEGY_LINEAR_PROBE) {
            if (__ht_expand(table)) {
                // expand table and retry
                return ht_set_entry(table, key, value, table->entries, table->capacity, allow_overwrite, allow_insert, plen);
            } else {
                // OOM
                return NULL;
            }
        } else {
            // TODO: ERROR
            return NULL;
        }
    } else {
        empty->key = key;
        empty->value = value;
        empty->next = NULL;
        if (prev != NULL) {
            prev->next = empty;
        }
    }
    
    if (plen != NULL) { // indicates we are expanding the table
        (*plen)++;
    }

    return key;
}

// // Internal function to set an entry (without expanding table).
// static void *ht_set_entry(ht *table, void *key, void* value, 
//     ht_entry* entries, size_t capacity, bool allow_overwrite, size_t *plen) {
    

        
//     // AND hash with capacity-1 to ensure it's within entries array.
//     uint64_t hash = hash_key(table, key);
//     size_t index = (size_t)(hash & (uint64_t)(capacity - 1));

//     ht_entry *ex_entry = &entries[index];

//     // Loop till we find an empty entry.
//     while (entries[index].key != NULL) {
//         if (__key_compare(table, key, entries[index].key) == 0) {
//             // Found key (it already exists), update value.
//             if (!allow_overwrite) {
//                 return NULL;
//             }
//             entries[index].value = value;
//             return entries[index].key;
//         }
//         // Key wasn't in this slot, move to next (linear probing).
//         index++;
//         if (index >= capacity) {
//             // At end of entries array, wrap around.
//             index = 0;
//         }
//     }

//     // Didn't find key, allocate+copy if needed, then insert it.
//     if (table->config->key_type == HASHTABLE_KEY_STR) {
//         if (plen != NULL) { // indicates we are expanding the table
//             key = strdup(key);
//             if (key == NULL) {
//                 return NULL;
//             }
//         }
//     } else if (table->config->key_type == HASHTABLE_KEY_INT){
//         if (table->config->key_size == 0) {
//             table->config->key_size = sizeof(int);
//         }
//         void *new_key = table->config->mem->alloc(table->config->key_size);
//         // use the pointer value as the key
//         memcpy(new_key, key, table->config->key_size);
//         key = new_key;
//     } else if (table->config->key_type == HASHTABLE_KEY_PTR){
//         // unsigned int ptr_val = (unsigned int)key;
//         // unsigned int *new_key = talloc(sizeof(unsigned int));
//         // new_key = NULL;
//         // while (new_key != NULL);
        
//         // *new_key = ptr_val;

//         // while (*new_key != ptr_val);

//         // // use the pointer addr as the key
//         // // memcpy(new_key, key, sizeof(unsigned int));
//         // key = new_key;
//     } else {
//         // TODO: custom key type?
//         errno = ENOTSUP;
//         return NULL;
//     }
    
//     entries[index].key = key;
//     entries[index].value = value;

//     if (plen != NULL) { // indicates we are expanding the table
//         (*plen)++;
//     }
//     return key;
// }


// Expand hash table to twice its current size. Return true on success,
// false if out of memory.
static bool __ht_expand(ht* table) {
    // Allocate new entries array.
    size_t new_capacity = table->capacity * 2;
    if (new_capacity < table->capacity) {
        return false;  // overflow (capacity would be too big)
    }
    ht_entry* new_entries = table->config->mem->calloc(new_capacity, sizeof(ht_entry));
    if (new_entries == NULL) {
        return false;
    }

    memset(new_entries, 0, new_capacity * sizeof(ht_entry));
    
    // Iterate entries, move all non-empty ones to new table's entries.
    for (size_t i = 0; i < table->capacity; i++) {
        ht_entry entry = table->entries[i];
        if (entry.key != NULL) {
            if (table->config->key_strategy == HASHTABLE_KEY_STRATEGY_CHAINING) {
                // TODO: not sure if this is necessary?
                // simply moving the root entry should move the chain
                // unless the hash index is different after the expand
                ht_entry *next = entry.next;

                entry.next = NULL;
                ht_set_entry(table, entry.key, entry.value, 
                    new_entries, new_capacity, true, true, NULL);
                
                while (next != NULL && next->key != NULL) {
                    ht_set_entry(table, next->key, next->value, 
                        new_entries, new_capacity, true, true, NULL);
                    
                    next = next->next;
                    next->next = NULL;
                }
            } else if (table->config->key_strategy == HASHTABLE_KEY_STRATEGY_LINEAR_PROBE) {
                ht_set_entry(table, entry.key, entry.value, 
                    new_entries, new_capacity, true, true, NULL);
            }
        }
    }
    

    // Free old entries array and update this table's details.
    table->config->mem->free(table->entries);
    table->entries = new_entries;
    table->capacity = new_capacity;
    return true;
}

static bool __ht_check_table_size(ht* table) {
    // If length will exceed half of current capacity, expand it.
    if (table->length >= table->capacity / 2) {
        return __ht_expand(table);
    }
    return true;
}

void *ht_insert(ht* table, void *key, void* value) {
    if (__ht_check_table_size(table)) {
        // Set entry and update length.
        return ht_set_entry(table, key, value, table->entries, table->capacity, false, true, &table->length);
    }
    return NULL;
}

void *ht_replace(ht* table, void *key, void* value) {
    if (__ht_check_table_size(table)) {
        // Set entry and update length.
        return ht_set_entry(table, key, value, table->entries, table->capacity, true, false, &table->length);
    }
    return NULL;
}

void *ht_set(ht* table, void *key, void* value) {
    if (__ht_check_table_size(table)) {
        // Set entry and update length.
        return ht_set_entry(table, key, value, table->entries, table->capacity, true, true, &table->length);
    }
    return NULL;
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
    if (table->length == 0) {
        return NULL;
    }
    
    void **keys = table->config->mem->alloc(sizeof(void *) * table->length);
    ht_entry* entries = table->entries;
    size_t table_len = table->length;
    size_t entry_count = 0;
    size_t i = 0;

    while (i < table->capacity) {
        if (entries[i].key != NULL) {
            if (entry_count == table_len - 1) {
                // mismatch between length and actual number of entries
                keys = table->config->mem->realloc(keys, sizeof(void *) * (table_len + 4));
                table_len += 4;
            }
            keys[entry_count++] = entries[i].key;

            if (table->config->key_strategy == HASHTABLE_KEY_STRATEGY_CHAINING) {
                ht_entry *next = entries[i].next;
                while (next != NULL && next->key != NULL) {
                    if (entry_count == table_len - 1) {
                        // mismatch between length and actual number of entries
                        keys = table->config->mem->realloc(keys, sizeof(void *) * (table_len + 4));
                        table_len += 4;
                    }
                    keys[entry_count++] = next->key;
                    next = next->next;
                }
            }
        }
        i++;
    }

    if (entry_count != table_len) {
        fatal(CODE_ERROR, "hashtable has become out of sync");
    }

    return keys;
}

void **ht_get_values(ht *table) {
    if (table->length == 0) {
        return NULL;
    }

    void **values = table->config->mem->alloc(sizeof(void *) * table->length);
    ht_entry* entries = table->entries;
    size_t table_len = table->length;
    size_t entry_count = 0;
    size_t i = 0;

    while (i < table->capacity) {
        if (entries[i].key != NULL) {
            if (entry_count >= table_len) {
                // mismatch between length and actual number of entries
                values = table->config->mem->realloc(values, sizeof(void *) * (table_len + 4));
                table_len += 4;
                break;
            }

            values[entry_count++] = entries[i].value;

            if (table->config->key_strategy == HASHTABLE_KEY_STRATEGY_CHAINING) {
                ht_entry *next = entries[i].next;
                while (next != NULL && next->key != NULL) {
                    if (entry_count >= table_len) {
                        // mismatch between length and actual number of entries
                        values = table->config->mem->realloc(values, sizeof(void *) * (table_len + 4));
                        table_len += 4;
                        break;
                    }
                    values[entry_count++] = next->value;
                    next = next->next;
                }
            }
        }
        i++;
    }

    return values;
}


size_t ht_get_len(ht *ht) {
    return ht->length;
}

size_t ht_get_size(ht *ht) {
    return ht->capacity * sizeof(ht_entry);
}