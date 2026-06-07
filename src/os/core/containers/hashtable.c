// https://github.com/benhoyt/ht


#include "t3_common.h"
#include "t3/core.h"
#include "t3/math.h"
#include "t3/core/mem.h"
#include "t3/core/atomic.h"
#include "t3/containers/hashtable.h"


#define __HASHTABLE_VALIDATE_TABLE 0


static code_t __hashtable_expand(hashtable_t *table);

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

#if OS_CAPS(CORE_ATOMIC)
static atomic_op_t *__global_lock = NULL;
#endif

static code_t __hashtable_lock(hashtable_t *self) {
#if OS_CAPS(CORE_ATOMIC)
    return lock_acquire(self->lock, self);
    // if (table->config.lock == LOCK_SCOPE_NONE) {
    //     return CODE_SUCCESS;
    // }

    // // since we use a hashtable to track allocations, we might reach here before atomic ops are initialized
    // // so we need to check if they are initialized before using them, only during startup
    // if (__atomic_ops_initialized()) {
    //     if (table->config.lock == NULL) {
    //         if (table->config.lock_type == LOCK_SCOPE_TRANSIENT) {
    //             table->config.lock = atomic_transient_begin();

    //             if (table->config.lock != NULL) {
    //                 if (atomic_op_is_active(table->config.lock)) {
    //                     return CODE_SUCCESS;
    //                 } else {
    //                     atomic_transient_end(table->config.lock);
    //                     table->config.lock = NULL;
    //                     return error(CODE_NULL_REF, "failed to activate atomic op");
    //                 }
    //             } else {
    //                 return error(CODE_NULL_REF, "failed to create transient atomic op");
    //             }
    //         } else {
    //             return error(CODE_NULL_REF, "hashtable_lock: lock is NULL but lock_type is set to %i", table->config.lock_type);
    //         }
    //     } else {
    //         if (table->config.lock_timeout > 0) {
    //             return atomic_op_begin_timeout(table->config.lock, table->config.lock_timeout);
    //         } else {
    //             return atomic_op_begin(table->config.lock);
    //         }
    //     }
    // }
#endif
    
    return CODE_UNHANDLED;
}

static code_t __hashtable_unlock(hashtable_t *self) {
#if OS_CAPS(CORE_ATOMIC)
    return lock_release(self->lock, self);

    // if (__atomic_ops_initialized()) {
    //     if (table->config.lock != NULL) {
    //         if (atomic_op_is_transient(table->config.lock)) {
    //             code_t result = atomic_transient_end(table->config.lock);
    //             table->config.lock = NULL;
    //             return result;
    //         } else {
    //             return atomic_op_end(table->config.lock);
    //         }
    //     }
    // }
#endif

    return CODE_UNHANDLED;
}


datatype_t hashtable_key_to_datatype(hashtable_key_type_t key_type) {
    if (key_type == HASHTABLE_KEY_INT) {
        return DATATYPE_INT;
    } else if (key_type == HASHTABLE_KEY_PTR) {
        return DATATYPE_PTR;
    } else if (key_type == HASHTABLE_KEY_STR) {
        return DATATYPE_STRING;
    } else if (key_type == HASHTABLE_KEY_CUSTOM) {
        return DATATYPE_UNKNOWN;
    } else {
        error(CODE_UNIMPLEMENTED, "unimplemented hashtable_key_type: %i", key_type);
        return DATATYPE_UNKNOWN;
    }
}


void hashtable_reset(hashtable_t *table) {
    // table->config = HASHTABLE_CONFIG();
    table->entries = NULL;
    table->length = 0;
    table->capacity = 0;
}

hashtable_t *hashtable_create(hashtable_config_t *config) {
    // Allocate space for hash table struct.
    hashtable_t *table = config->mem->alloc(sizeof(hashtable_t));
    hashtable_init(table, config);
    return table;
}

code_t hashtable_init(hashtable_t *self, hashtable_config_t *config) {
    // TODO: somehow inherit from container
    if (self == NULL) {
        return CODE_NULL_REF;
    }

#if OS_CAPS(CORE_ATOMIC)
#endif

    self->length = 0;
    self->capacity = config->init_capacity == 0 ? HASHTABLE_INITIAL_CAPACITY_DEF : MAX(config->init_capacity, HASHTABLE_INITIAL_CAPACITY_MIN);
    self->config = *config;
    if (self->config.mem == NULL) {
        self->config.mem = ALLOCATOR_DEFAULT;
    }

    if (self->config.key_type == HASHTABLE_KEY_INT) {
        if (self->config.key_size == 0) {
            self->config.key_size = sizeof(int);
        }
    } else if (self->config.key_type == HASHTABLE_KEY_PTR) {
        self->config.key_size = sizeof(__ptr_t);
    }

    // Allocate (zero'd) space for entry buckets.
    self->entries = MALLOC0_FROM(self->config.mem, sizeof(hashtable_entry_t) * self->capacity);
    if (self->entries == NULL) {
        // self->config.mem->free(self); // error, free table before we return!
        return CODE_ALLOC_FAIL;
    }

#if OS_CAPS(CORE_ATOMIC)
    self->lock = NULL;

    if (lock_config_is_valid(&self->config.lock)) {
        self->lock = lock_create(self);
        if (self->lock == NULL) {
            return error(CODE_ALLOC_FAIL, "hashtable_init: failed to create lock");
        }
        try_fail(lock_configure(self->lock, self, &self->config.lock, &__global_lock));
    }

    // if (self->config.lock_type == LOCK_SCOPE_LOCAL && self->config.lock == NULL) {
    //     self->config.lock = atomic_op_create();
    //     if (self->config.lock == NULL) {
    //         return error(CODE_ALLOC_FAIL, "hashtable_init: failed to create local lock");
    //     }
    // } else if (self->config.lock_type == LOCK_SCOPE_GLOBAL && __global_lock == NULL) {
    //     __global_lock = atomic_op_create();
    //     if (__global_lock == NULL) {
    //         return error(CODE_ALLOC_FAIL, "hashtable_init: failed to create global lock");
    //     } else {
    //         self->config.lock = __global_lock;
    //     }
    // }
#endif
    // memset(self->entries, 0, sizeof(hashtable_entry_t) * self->capacity);

    return CODE_SUCCESS;
}

bool hashtable_is_initialized(hashtable_t *table) {
    return table != NULL && table->entries != NULL;
}

static uint64_t __hash_key(hashtable_t *table, void *key) {
    if (table->config.key_hasher == NULL) {
        table->config.key_hasher = def_hasher->hash_key;
    }

    if (table->config.key_type == HASHTABLE_KEY_STR) {
        return table->config.key_hasher(key, table->config.key_size);
    } else if (table->config.key_type == HASHTABLE_KEY_INT) {
        return table->config.key_hasher(key, table->config.key_size);
    } else if (table->config.key_type == HASHTABLE_KEY_PTR) {
        return table->config.key_hasher(&key, table->config.key_size);
    } else if (table->config.key_type == HASHTABLE_KEY_CUSTOM) {
        // TODO: just treat custom as a ptr for now? it's the users responsibility to provide a custom key_hasher?
        return table->config.key_hasher(&key, table->config.key_size);
    } else {
        error(CODE_UNIMPLEMENTED, "unimplemented hashtable_key_type: %i", table->config.key_type);
        return 0;
    }
}

static int __key_compare(hashtable_t *table, void *a, void *b) {
    if (a == NULL && b == NULL) {
        return 0;
    } else if (a == NULL) {
        return 1;
    } else if (b == NULL) {
        return -1;
    } else {
        if (table->config.key_comparer != NULL) {
            return table->config.key_comparer(a, b);
        } else {
            if (table->config.key_type == HASHTABLE_KEY_INT) {
                if (a == NULL) {
                    return 1;
                } else if (b == NULL) {
                    return -1;
                } else {
                    return memcmp(a, b, table->config.key_size);
                }
            } else if (table->config.key_type == HASHTABLE_KEY_PTR) {
                return a - b;
                // unsigned int ptr_val = (unsigned int)b;
                // return memcmp(a, &ptr_val, sizeof(__ptr_t));
            } else if (table->config.key_type == HASHTABLE_KEY_STR) {
                // default to string compare
                // TODO: if both keys are null should this return 0? or never count null keys as equal?
                if (a == NULL) {
                    return 1;
                } else if (b == NULL) {
                    return -1;
                } else {
                    return strcmp(a, b);
                }
            } else if (table->config.key_type == HASHTABLE_KEY_CUSTOM) {
                if (table->config.key_comparer != NULL) {
                    return table->config.key_comparer(a, b);
                } else {
                    error(CODE_NULL_REF, "hashtable key_type CUSTOM but no key_comparer provided");
                    return 0;
                }
            } else {
                error(CODE_UNIMPLEMENTED, "unimplemented hashtable_key_type: %i", table->config.key_type);
                return 0;
            }
        }
    }
}

// WARNING: ALLOCS
static void **__hashtable_get_keys(hashtable_t *table, hashtable_entry_t* entries, size_t capacity) {
    if (table->length == 0) {
        return NULL;
    }
    
    void **keys = MALLOC_FROM(table->config.mem, sizeof(void *) * table->length);
    size_t table_len = table->length;
    size_t entry_count = 0;
    size_t i = 0;

    while (i < capacity) {
        if (entries[i].key != NULL) {
            if (entry_count == table_len) {
                warn("mismatch between length and actual number of entries");
                table_len++;
                keys = REALLOC_FROM(table->config.mem, keys, sizeof(void *) * table_len);
            }
            keys[entry_count++] = entries[i].key;

            if (table->config.key_strategy == HASHTABLE_KEY_STRATEGY_CHAINING) {
                hashtable_entry_t *next = entries[i].next;
                while (next != NULL && next->key != NULL) {
                    if (entry_count == table_len) {
                        warn("mismatch between length and actual number of entries");
                        table_len++;
                        keys = REALLOC_FROM(table->config.mem, keys, sizeof(void *) * table_len);
                    }
                    keys[entry_count++] = next->key;
                    next = next->next;
                }
            }
        }
        i++;
    }

    if (entry_count != table_len) {
        error(CODE_ERROR, "ht[%s] entry_count=%i, table_len=%i", debug_name_get(&table->config), entry_count, table_len);
        for (i = 0; i < entry_count; i++) {
            debug("    key[%d]: %x", i, keys[i]);
        }
        fatal(CODE_ERROR, "hashtable has become out of sync. entry_count=%i, table_len=%i", entry_count, table_len);
    }

    return keys;
}

#if __HASHTABLE_VALIDATE_TABLE
static void __validate_table(hashtable_t *table, hashtable_entry_t* entries, size_t capacity) {
    if (table->capacity == capacity) { // otherwise we are in the process of expanding the table
        // check that the number of entries in the table matches the length of the hashtable
        debug("==== VALIDATE_HASHTABLE BEGIN ====");
        len_t index = 0;
        len_t entry_count = 0;
        size_t start = index;
        do {
            hashtable_entry_t *entry = &entries[index];
            while (entry != NULL) {
                if (entry->key != NULL) {
                    debug("    key[%d]: %x, count=%i", index, entry->key, entry_count);
                    entry_count++;
                }

                entry = entry->next;
            }
            
            index++;
            if (index >= capacity) {
                index = 0;
            }
        } while (index != start);

        if (entry_count != table->length) {
            error(CODE_ERROR, "ht[%s] entry_count=%i, table_len=%i", debug_name_get(&table->config), entry_count, table->length);
        }

        debug("==== VALIDATE_HASHTABLE END ====");
    }
    // debug("ht[%s] table len: %d", debug_name_get(&table->config), table->length);
    // void **keys = __hashtable_get_keys(table, entries, capacity);
    // for (int i = 0; i < table->length; i++) {
    //     debug("    key[%d]: %x", i, keys[i]);
    // }
    // table->config.mem->free(keys);
}
#endif

static hashtable_entry_t *__hashtable_find_empty(hashtable_t *table, hashtable_entry_t* entries, 
    index_t index, index_t *out_index, hashtable_entry_t **out_prev) {
    index_t start_index = index;

    if (table->config.key_strategy == HASHTABLE_KEY_STRATEGY_CHAINING) {
        hashtable_entry_t *entry = &entries[index];
        *out_prev = NULL;
        if (out_index != NULL) {
            *out_index = index;
        }
        while (entry != NULL) {
            if (entry->key == NULL) {
                return entry;
            }
            *out_prev = entry;
            entry = entry->next;
        }
    } else if (table->config.key_strategy == HASHTABLE_KEY_STRATEGY_LINEAR_PROBE) {
        out_prev = NULL; // not used in linear probe

        do {
            if (entries[index].key == NULL) {
                if (out_index != NULL) {
                    *out_index = index;
                }
                return &entries[index];
            }
            
            index++;

            if (index >= table->capacity) {
                index = 0;
            }
        } while (index != start_index);
    } else {
        // TODO: ERROR
    }

    if (out_index != NULL) {
        *out_index = INDEX_NOT_FOUND;
    }

    return NULL;
}

static hashtable_entry_t* __hashtable_find(hashtable_t *table, hashtable_entry_t* entries, 
    size_t capacity, void *key, index_t *out_index, bool lock_table) {
    // AND hash with capacity-1 to ensure it's within entries array.
    if (lock_table) {
        if_not_try(__hashtable_lock(table)) {
            return NULL;
        }
    }

    hashtable_entry_t *result = NULL;
    uint64_t hash = __hash_key(table, key);
    size_t index = (size_t)(hash & (uint64_t)(capacity - 1));
    len_t entry_count = 0;

    if (table->config.key_strategy == HASHTABLE_KEY_STRATEGY_CHAINING) {
        // start looking at the index provided by the hash, but loop through the entire table
        // until we find the key we are looking for
        size_t start = index;
        do {
            hashtable_entry_t *entry = &entries[index];
            while (entry != NULL) {
                if (entry->key != NULL) {
                    entry_count++;
                    if (__key_compare(table, key, entry->key) == 0) {
                        result = entry;
                        if (out_index != NULL) {
                            *out_index = index;
                        }
                        goto cleanup;
                    }
                }

                entry = entry->next;
            }
            
            index++;
            if (index >= capacity) {
                index = 0;
            }
        } while (index != start);
    } else if (table->config.key_strategy == HASHTABLE_KEY_STRATEGY_LINEAR_PROBE) {
        // Loop till we find an empty entry.
        size_t start = index;
        // while (entries[index].key != NULL) {
        do {
            if (__key_compare(table, key, entries[index].key) == 0) {
                // Found key, return value.
                if (out_index != NULL) {
                    *out_index = index;
                }
                result = &entries[index];
                goto cleanup;
            }
            // Key wasn't in this slot, move to next (linear probing).
            index++;
            if (index >= capacity) {
                // At end of entries array, wrap around.
                index = 0;
            }

            // if (index == start) {
            //     // we've looped around and found no empty slots
            //     // table needs to be expanded
                
            //     return NULL;
            // }
        } while (index != start);
    } else {
        // TODO: ERROR
    }

cleanup:
    if (lock_table) {
        try(__hashtable_unlock(table));
    }

    // if table->capacity != capacity, then we are in the process of expanding the table
    // so we may have false negatives in finding keys?
    // if (result == NULL && table->capacity == capacity) {
    //     // didn't find the key, let's verify that the number of entries we found agrees with the table length
    //     if (entry_count != table->length) {
    //         error(CODE_ERROR, "ht[%s] entry_count=%i, table_len=%i", debug_name_get(&table->config), entry_count, table->length);
    //         __hashtable_find(table, entries, capacity, key, out_index, false);
    //     }
    // }
#if __HASHTABLE_VALIDATE_TABLE
    __validate_table(table, entries, capacity);
#endif
    return result;
}

void* hashtable_get(hashtable_t *table, void *key) {
    if (table->length == 0) {
        return NULL;
    }
    
    hashtable_entry_t *entry = __hashtable_find(table, table->entries, table->capacity, key, NULL, true);

    if (entry != NULL) {
        return entry->value;
    } else {
        return NULL;
    }
}

code_t hashtable_remove(hashtable_t *table, void *key, void **out_removed) {
    try_fail(__hashtable_lock(table));

    code_t result = CODE_KEY_NOT_FOUND;
    index_t index = INDEX_INVALID;
    hashtable_entry_t *entry = __hashtable_find(table, table->entries, table->capacity, key, &index, false);

    if (entry == NULL) {
        result = CODE_KEY_NOT_FOUND;
        goto cleanup;
    } else {
        if (entry->key != NULL) {
            if (table->config.key_type != HASHTABLE_KEY_PTR) {
                FREE_FROM(table->config.mem, entry->key);
            }
        } else {
            warn("found entry with null key");
        }

        if (out_removed != NULL) {
            *out_removed = entry->value;
        }
        
        entry->key = NULL;
        entry->value = NULL;
        // table->config.mem->free(entry);
        table->length--;

        if (table->config.key_strategy == HASHTABLE_KEY_STRATEGY_CHAINING) {
            // shift the rest of the entries to the left
            hashtable_entry_t *prev = entry;
            hashtable_entry_t *next = entry->next;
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
        } else if (table->config.key_strategy == HASHTABLE_KEY_STRATEGY_LINEAR_PROBE) {
            result = error(CODE_UNIMPLEMENTED, "hashtable_remove: linear probing not implemented");
            goto cleanup;
            // shift the rest of the entries to the left
            // will leave us with an extra null entry at the end but that's ok
            // it will be used or cleaned up eventually

            // TODO: is this shift safe/necessary? won't it put entries out of their hashed index?
            // hashtable_entry_t* entries = table->entries;

            // while (entries[index].key != NULL && index < table->capacity) {
            //     entries[index].key = entries[index + 1].key;
            //     entries[index].value = entries[index + 1].value;
            //     index += 1;
            // }
        }
#if __HASHTABLE_VALIDATE_TABLE
        __validate_table(table, table->entries, table->capacity);
#endif
        
        result = CODE_SUCCESS;
    }

cleanup:
    try_fail(__hashtable_unlock(table));
    
    return result;
}

code_t hashtable_delete(hashtable_t *table, void *key) {
    return hashtable_remove(table, key, NULL);
}

bool hashtable_contains_key(hashtable_t *table, void *key) {
    return __hashtable_find(table, table->entries, table->capacity, key, NULL, true) != NULL;
}

// Internal function to set an entry (without expanding table).
static code_t __hashtable_set_entry(hashtable_t *table, void *key, void* value, 
    hashtable_entry_t* entries, size_t capacity, bool allow_overwrite, bool allow_insert, 
    size_t *plen, bool lock) {
    if (lock) {
        try_fail(__hashtable_lock(table));
    }
    
    bool is_expanding = capacity > table->capacity;
    code_t result = CODE_SUCCESS;
    index_t index = INDEX_INVALID;
    bool added_entry = false;
    hashtable_entry_t *entry;
    if (is_expanding) {
        entry = NULL;
    } else {
        entry = __hashtable_find(table, entries, capacity, key, &index, false);
    }

    // debug("ht[%s] set_entry: key=%x, index=%i, table_len=%i", table->config.name, key, index, table->length);

    if (entry != NULL) {
        if (!allow_overwrite) {
            result = CODE_KEY_EXISTS;
            goto cleanup;
        }
        entry->value = value;
        result = CODE_SUCCESS;
        goto cleanup;
    } else {
        if (!allow_insert) {
            result = CODE_NOT_FOUND;
            goto cleanup;
        }
    }

    // if we are expanding the table, we don't need to allocate a new key it is already allocated
    // and just needs to be inserted into the new entries array
    if (!is_expanding) {
        // Didn't find key, allocate+copy if needed, then insert it.
        if (table->config.key_type == HASHTABLE_KEY_STR) {
            key = STRDUP_FROM(table->config.mem, key);
            if (key == NULL) {
                result = CODE_ALLOC_FAIL;
                goto cleanup;
            }
        } else if (table->config.key_type == HASHTABLE_KEY_INT){
            if (table->config.key_size == 0) {
                table->config.key_size = sizeof(int);
            }
            void *new_key = MALLOC_FROM(table->config.mem, table->config.key_size);
            // use the pointer value as the key
            MEMCPY_FROM(table->config.mem, new_key, key, table->config.key_size);
            key = new_key;
        } else if (table->config.key_type == HASHTABLE_KEY_PTR){
            // // use the pointer addr as the key?
            // // memcpy(new_key, key, sizeof(unsigned int));
            // key = new_key;
        } else {
            // TODO: custom key type?
            result = CODE_UNIMPLEMENTED;
            goto cleanup;
        }
    }

    if (index < 0 || index > capacity) {
        // we've got a bad index, or no index... re-hash key and try again
        uint64_t hash = __hash_key(table, key);
        index = (size_t)(hash & (uint64_t)(capacity - 1));
    }

    index_t new_index = INDEX_INVALID;
    hashtable_entry_t *prev = NULL;
    hashtable_entry_t *empty = __hashtable_find_empty(table, entries, index, &new_index, &prev);

    if (empty == NULL) {
        // table needs to be expanded
        if (table->config.key_strategy == HASHTABLE_KEY_STRATEGY_CHAINING) {
            if (prev == NULL) {
                result = fatal(CODE_ERROR, "creating orphaned entry");
                goto cleanup;
            }
            // alloc new entry at end of chain
            // TODO: this fires a lot creating lots of small allocations and maybe leading to fragmentation?
            // would it be better to allocate a chunk of memory to grab empty entries from?
            empty = MALLOC_FROM(table->config.mem, sizeof(hashtable_entry_t));
            if (empty == NULL) {
                result = CODE_ALLOC_FAIL;
                goto cleanup;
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
            added_entry = true;
        } else if (table->config.key_strategy == HASHTABLE_KEY_STRATEGY_LINEAR_PROBE) {
            if_try(__hashtable_expand(table)) {
                // TODO: shouldn't reach here, all public methods validate table size and expand before setting...
                // expand table and retry
                warn("ht[%s] expanded within set_entry", debug_name_get(&table->config));
                result = __hashtable_set_entry(table, key, value, table->entries, table->capacity, allow_overwrite, allow_insert, plen, false);
                goto cleanup;
            } else {
                // OOM
                result = CODE_OUT_OF_MEMORY;
                goto cleanup;
            }
        } else {
            // TODO: ERROR
            result = CODE_UNIMPLEMENTED;
            goto cleanup;
        }
    } else {
        empty->key = key;
        empty->value = value;
        empty->next = NULL;
        if (prev != NULL) {
            prev->next = empty;
        }
        added_entry = true;
    }
    
    if (added_entry && plen != NULL) { // plen == NULL indicates we are expanding the table
        (*plen)++;
#if __HASHTABLE_VALIDATE_TABLE
        __validate_table(table, entries, capacity);
#endif
    }

cleanup:
    if (lock) {
        try_fail(__hashtable_unlock(table));
    }

    return result;
}

// Expand hash table to twice its current size. Return true on success,
// false if out of memory.
static code_t __hashtable_expand(hashtable_t *table) {
    // Allocate new entries array.
    try_fail(__hashtable_lock(table));
    code_t result = CODE_SUCCESS;

    size_t new_capacity = table->capacity * 2;
    if (new_capacity < table->capacity) {
        result = CODE_OVERFLOW;  // overflow (capacity would be too big)
        goto cleanup;
    }

    // hashtable_entry_t* new_entries = table->config.mem->calloc(new_capacity, sizeof(hashtable_entry_t));
    hashtable_entry_t* new_entries = MALLOC0_FROM(table->config.mem, new_capacity * sizeof(hashtable_entry_t));
    if (new_entries == NULL) {
        result = CODE_ALLOC_FAIL;
        goto cleanup;
    }

    // memset(new_entries, 0, new_capacity * sizeof(hashtable_entry_t));
#if __HASHTABLE_VALIDATE_TABLE
    __validate_table(table, table->entries, table->capacity);
#endif
    
    // Iterate entries, move all non-empty ones to new table's entries.
    for (size_t i = 0; i < table->capacity; i++) {
        hashtable_entry_t entry = table->entries[i];
        if (entry.key != NULL) {
            if (table->config.key_strategy == HASHTABLE_KEY_STRATEGY_CHAINING) {
                // TODO: not sure if this is necessary?
                // simply moving the root entry should move the chain
                // unless the hash index is different after the expand
                hashtable_entry_t *current = entry.next;

                entry.next = NULL;
                __hashtable_set_entry(table, entry.key, entry.value, 
                    new_entries, new_capacity, true, true, NULL, false);
                
                while (current != NULL) {
                    if (current->key != NULL) {
                        __hashtable_set_entry(table, current->key, current->value, 
                            new_entries, new_capacity, false, true, NULL, false);
                    }
                    
                    current = current->next;

                    // if (current != NULL) {
                    //     prev->next = NULL;
                    // }
                }
            } else if (table->config.key_strategy == HASHTABLE_KEY_STRATEGY_LINEAR_PROBE) {
                __hashtable_set_entry(table, entry.key, entry.value, 
                    new_entries, new_capacity, false, true, NULL, false);
            }
        } else if (entry.value != NULL || entry.next != NULL) {
            result = error(CODE_NULL_REF, "found hashtable entry with null key but non-null value or next");
        }
    }
    

    // Free old entries array and update this table's details.
    if (table->entries != NULL) {
        FREE_FROM(table->config.mem, table->entries);
    }
    table->entries = new_entries;
    table->capacity = new_capacity;

#if __HASHTABLE_VALIDATE_TABLE
    __validate_table(table, table->entries, table->capacity);
#endif

cleanup:
    try_fail(__hashtable_unlock(table));

    return result;
}

static code_t __hashtable_check_table_size(hashtable_t *table) {
    // If length will exceed half of current capacity, expand it.
    if (table->length >= table->capacity / 2) {
        return __hashtable_expand(table);
    }
    return CODE_SUCCESS;
}

code_t hashtable_insert(hashtable_t *table, void *key, void* value) {
    code_t result = __hashtable_check_table_size(table);

    RETURN_ON_FAILURE;

    // Set entry and update length.
    return __hashtable_set_entry(table, key, value, table->entries, table->capacity, false, true, &table->length, true);
}

code_t hashtable_replace(hashtable_t *table, void *key, void* value) {
    code_t result = __hashtable_check_table_size(table);

    RETURN_ON_FAILURE;

    // Set entry and update length.
    return __hashtable_set_entry(table, key, value, table->entries, table->capacity, true, false, &table->length, true);
}

code_t hashtable_set(hashtable_t *table, void *key, void* value) {
    code_t result = __hashtable_check_table_size(table);

    RETURN_ON_FAILURE;

    // Set entry and update length.
    return __hashtable_set_entry(table, key, value, table->entries, table->capacity, true, true, &table->length, true);
}


size_t hashtable_length(hashtable_t *table) {
    return table->length;
}

// WARNING: ALLOCS
void **hashtable_get_keys(hashtable_t *table) {
    return __hashtable_get_keys(table, table->entries, table->capacity);
}

// WARNING: ALLOCS
void **hashtable_get_values(hashtable_t *table) {    
    if (table->length == 0) {
        return NULL;
    }

    if_not_try(__hashtable_lock(table));
    return NULL;

    void **values = MALLOC_FROM(table->config.mem, (sizeof(void *) * table->length));
    hashtable_entry_t* entries = table->entries;
    size_t table_len = table->length;
    size_t entry_count = 0;
    size_t i = 0;

    while (i < table->capacity) {
        if (entries[i].key != NULL) {
            if (entry_count >= table_len) {
                // mismatch between length and actual number of entries
                values = REALLOC_FROM(table->config.mem, values, sizeof(void *) * (table_len + 4));
                table_len += 4;
                break;
            }

            values[entry_count++] = entries[i].value;

            if (table->config.key_strategy == HASHTABLE_KEY_STRATEGY_CHAINING) {
                hashtable_entry_t *next = entries[i].next;
                while (next != NULL && next->key != NULL) {
                    if (entry_count >= table_len) {
                        // mismatch between length and actual number of entries
                        values = REALLOC_FROM(table->config.mem, values, sizeof(void *) * (table_len + 4));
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

    try(__hashtable_unlock(table));

    return values;
}


len_t hashtable_get_count(hashtable_t *ht) {
    return ht->length;
}

len_t hashtable_get_size(hashtable_t *ht) {
    return ht->capacity * sizeof(hashtable_entry_t);
}

bool hashtable_try_get(hashtable_t *self, void *key, void **value) {
    // TODO: based on err_on_miss config?
    void *result = hashtable_get(self, key);

    if (value != NULL) {
        *value = result;
    }
    return result != NULL;
}

static void *__hashtable_iterator_next(iterator_t *itr) {
    // Loop til we've hit end of entries array.
    hashtable_t *table = itr->container;
    long i = (long)itr->state;
    hashtable_entry_t *current = NULL;

    if (table->config.key_strategy == HASHTABLE_KEY_STRATEGY_CHAINING) {
        if (itr->dir == ITERATOR_DIR_FORWARD) {
            do {
                if (itr->current != NULL) {
                    // we are in the middle of a chain, so we need to continue
                    // from the last entry we returned
                    if (itr->target == ITERATOR_TARGET_CONTAINER_ITEM) {
                        current = ((hashtable_entry_t *)itr->current);
                    } else if (itr->target == ITERATOR_TARGET_ITEM_INDEX) {
                        current = &table->entries[i];
                        while (current != NULL && current->key != itr->current) {
                            current = current->next;
                        }
                    } else if (itr->target == ITERATOR_TARGET_ITEM_VALUE) {
                        current = &table->entries[i];
                        // TODO: this requires that values are unique, otherwise we may get stuck in a loop
                        while (current != NULL && current->value != itr->current) {
                            current = current->next;
                        }
                    }

                    if (current != NULL) {
                        current = current->next;
                    }
                    itr->current = NULL;
                } else if (i >= 0) {
                    // we are at the start of an entry chain, so we need to find the next entry
                    current = &table->entries[i];
                }

                while (current != NULL && current->key == NULL) {
                    current = current->next;
                }

                if (current != NULL) {
                    // Found next non-empty item, update iterator key and value.
                    break;
                }
            } while (++i < table->capacity);
        } else if (itr->dir == ITERATOR_DIR_REVERSE) {
            do {
                hashtable_entry_t *current = NULL;
                hashtable_entry_t *prev = NULL;

                if (itr->current != NULL) {
                    // we are in the middle of a chain, so we need to continue
                    // from the last entry we returned
                    current = ((hashtable_entry_t *)itr->current);
                    itr->current = NULL;

                    prev = &table->entries[i];

                    while (prev != NULL) {
                        if (itr->target == ITERATOR_TARGET_CONTAINER_ITEM) {
                            if (prev->next == itr->current) {
                                break;
                            }
                        } else if (itr->target == ITERATOR_TARGET_ITEM_INDEX) {
                            if (prev->next->key == itr->current) {
                                break;
                            }
                        } else if (itr->target == ITERATOR_TARGET_ITEM_VALUE) {
                            if (prev->next->value == itr->current) {
                                break;
                            }
                        }

                        prev = prev->next;
                    }

                    current = prev;
                } else if (i >= 0 && i < table->capacity) {
                    // we are at the start of an entry chain, so we need to find the next entry
                    current = &table->entries[i];
                }

                while (current != NULL && current->key == NULL) {
                    prev = &table->entries[i];

                    while (prev != NULL && prev->next != current) {
                        prev = prev->next;
                    }
                    
                    current = prev;
                }

                if (current != NULL) {
                    // Found next non-empty item, update iterator key and value.
                    break;
                }
            } while (--i >= 0);
        }
    } else if (table->config.key_strategy == HASHTABLE_KEY_STRATEGY_LINEAR_PROBE) {
        if (itr->dir == ITERATOR_DIR_FORWARD) {
            while (++i < table->capacity) {
                // Loop til we find an empty entry.
                if (table->entries[i].key != NULL) {
                    // Found next non-empty item, update iterator key and value.
                    current = &table->entries[i];
                    break;
                }
            }
        } else if (itr->dir == ITERATOR_DIR_REVERSE) {
            while (--i > 0) {
                if (table->entries[i].key != NULL) {
                    // Found next non-empty item, update iterator key and value.
                    current = &table->entries[i];
                    break;
                }
            }
        } else {
            error(CODE_INVALID_ARGS, "unsupported iterator direction %d", itr->dir);
        }
    } else {
        error(CODE_INVALID_ARGS, "unsupported hashtable key_strategy %d", table->config.key_strategy);
    }

    if (current != NULL) {
        // Found next non-empty item, update iterator key and value.
        itr->state = (ptr_t)i;

        if (itr->target == ITERATOR_TARGET_CONTAINER_ITEM) {
            return current;
        } else if (itr->target == ITERATOR_TARGET_ITEM_INDEX) {
            return current->key;
        } else if (itr->target == ITERATOR_TARGET_ITEM_VALUE) {
            return current->value;
        } else {
            error(CODE_INVALID_ARGS, "unsupported iterator target %d", itr->target);
            return NULL;
        }
    } else {
        try(__hashtable_unlock(table));

        return iterator_end(itr);
    }
}

code_t hashtable_get_iterator(hashtable_t *table, iterator_t *itr, iterator_target_t target, iterator_item_type_t item_type, iterator_dir_t dir) {
    // TODO: should an iterator lock the table until it's done? what if it never finishes?
    try_fail(__hashtable_lock(table));

    iterator_init(itr, table, __hashtable_iterator_next, target, item_type, dir);
    
    if (dir == ITERATOR_DIR_FORWARD) {
        itr->state = (ptr_t)-1;
    } else if (dir == ITERATOR_DIR_REVERSE) {
        itr->state = (ptr_t)table->capacity;
    } else {
        return error(CODE_INVALID_ARGS, "unsupported iterator direction %d", dir);
    }
    
    return CODE_SUCCESS;
}

code_t hashtable_clear(hashtable_t *self, bool free_values) {
    validate(self != NULL);

    try_fail(__hashtable_lock(self));
    
    size_t i = 0;
    while (i < self->capacity) {
        if (self->entries[i].key != NULL || self->entries[i].value != NULL) {
            if (self->config.on_remove != NULL) {
                self->config.on_remove(self->entries[i].key, self->entries[i].value);
            }
            if (self->entries[i].key != NULL) {
                if (self->config.key_type == HASHTABLE_KEY_INT ||
                    self->config.key_type == HASHTABLE_KEY_STR) {
                    self->config.mem->free(self->entries[i].key);
                }
                self->entries[i].key = NULL;
            }
            if (self->entries[i].value != NULL) {
                if (free_values) {
                    // this can be dangerous if the value could possibly be a pointer to
                    // static or stack memory... safer to use try_free unless we are sure
                    self->config.mem->try_free(self->entries[i].value);
                }
                self->entries[i].value = NULL;
            }
            self->length--;
        }
        i++;
    }

    try_fail(__hashtable_unlock(self));

    return CODE_SUCCESS;
}

code_t hashtable_dispose(hashtable_t *self, bool free_values) {
    validate(self != NULL);

    try_fail(__hashtable_lock(self));

    if (self->entries != NULL) {
        // First free allocated keys.
        if (self->config.key_type == HASHTABLE_KEY_INT ||
            self->config.key_type == HASHTABLE_KEY_STR) {
            for (size_t i = 0; i < self->capacity; i++) {
                if (self->entries[i].key != NULL) {
                    TRY_FREE_FROM(self->config.mem, self->entries[i].key);
                }

                if (self->entries[i].value != NULL && free_values) {
                    TRY_FREE_FROM(self->config.mem, self->entries[i].value);
                }
            }
        }

        // Then free entries array and table itself.
        FREE_FROM(self->config.mem, self->entries);
    }

    hashtable_reset(self);

    try_fail(__hashtable_unlock(self));

#if OS_CAPS(CORE_ATOMIC)
    // TODO: dispose of the atomic op?
    // atomic_op_dispose(self->config.lock);
    lock_dispose(self->lock, self);
    // self->config.lock = NULL;
#endif

    return CODE_SUCCESS;
}
