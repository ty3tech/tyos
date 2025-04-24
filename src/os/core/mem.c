#include "t3/t3_config.h"
#include "t3/mem.h"
#include "t3/core/mem.h"
#include "t3/core/log.h"
#include "t3/containers/hashtable.h"
#include "t3/containers/array.h"
#include <stdarg.h>

// .data + .bss
#define __STATIC_MEM_ALLOCD 28692
// .text
#define __STATIC_FLASH_ALLOCD 206772

#define __INIT_FREE (BOARD_RAM_SIZE - __STATIC_MEM_ALLOCD)


const allocator_t alloc_os;
const allocator_t alloc_std;
static alloc_stats_t __os_stats;
static alloc_stats_t __std_stats;
// static const alloc_stats_t *__stats();

// TODO: is it necessary to store these in a hash? 
// or can we simply look for the mem_alloc based of the ptr
// and know whether it's valid or not? i.e. if the mem_alloc has the ptr it's valid
static hashtable_t __allocs = {0};


static len_t __alloc_stats_available(alloc_stats_t *stats);
static void __alloc_stats_add(alloc_stats_t *stats, size_t allocd, size_t freed);
static void __alloc_stats_update_frame(alloc_stats_t *stats);

static alloc_stats_t *__unlock_stats(const allocator_t *allocator) {
    return (alloc_stats_t *)allocator->stats;
}

static void __set_largest_alloc(alloc_stats_t *stats, mem_alloc_t *alloc) {
#if TRACK_LARGEST_ALLOC
    if (stats != NULL && alloc != NULL && (stats->largest_alloc == NULL || alloc->size > stats->largest_alloc->size)) {
        stats->largest_alloc = alloc;
    }
#endif
}

//======== ERROR HANDLING ========//
static const char *__alloc_summary_template = 
"\r\n\t::FRAME ALLOCATIONS::\r\n \
\t\tframe alloc[%i]: %i bytes\r\n \
\t\tframe freed[%i]: %i bytes\r\n \
\t\t\tframe remain[%i]: %i bytes\r\n \
\t::TOTAL ALLOCATIONS::\r\n \
\t\ttotal alloc[%i]: %i bytes\r\n \
\t\ttotal freed[%i]: %i bytes\r\n \
\t\t\ttotal remain[%i]: %i bytes\r\n \
\t::LARGEST ALLOCATION::\r\n \
\t\tptr: %p, size: %i, time: %lu\r\n \
\r\n";

void __print_allocs_summary(const allocator_t *allocator) {
    alloc_stats_t *stats = __unlock_stats(allocator);
#if OS_CAPS(CORE_LOG)
    info((char*)__alloc_summary_template, 
        stats->frame.alloc_count, stats->frame.allocd,
        stats->frame.free_count, stats->frame.freed,
        stats->frame.alloc_count - stats->frame.free_count,
        stats->frame.allocd - stats->frame.freed,
        stats->total.alloc_count, stats->total.allocd,
        stats->total.free_count, stats->total.freed,
        stats->total.alloc_count - stats->total.free_count,
        stats->total.allocd - stats->total.freed
#if TRACK_LARGEST_ALLOC
        , stats->largest_alloc->ptr, stats->largest_alloc->size, stats->largest_alloc->time
#else   
        , NULL, 0, 0
#endif
    );
#endif
}

static void __print_tracked_allocs() {
#if OS_CAPS(CORE_LOG)
    len_t key_count = hashtable_get_count(&__allocs);

    if (key_count > 0) {
        mem_alloc_t *alloc;
        void **keys = hashtable_get_keys(&__allocs);
        void *usr_ptr;

        info("::ALLOCATIONS::");
        indent(1);

        for (int i = 0; i < key_count; i++) {
            void *key = keys[i];
            if (key == NULL) {
                warn("found null key in allocs hash at index %i", i);
                continue;
            }
            usr_ptr = key + sizeof(mem_alloc_t);
            if (hashtable_try_get(&__allocs, key, (void**)&alloc) && alloc != NULL) {
                if (alloc->ptr == NULL) {
                    error(CODE_NULL_REF, "!! alloc %p, size=%i, time=%lu does not contain a ptr", key, alloc->size, alloc->time);
                } else if (alloc->ptr != usr_ptr) {
                    error(CODE_INVALID_DATA, "!! alloc %p, size=%i, time=%lu: ptr does not match key: %p", alloc->ptr, alloc->size, alloc->time, key);
                } else {
                    info(">> alloc %p, size=%i, time=%lu", alloc->ptr, alloc->size, alloc->time);
                }
            } else {
                error(CODE_KEY_NOT_FOUND, "!! failed to find allocation for key %p", key);
            }
        }
        indent(-1);

        free(keys);
    }
#endif
}

static void __mem_error(code_t code, char *msg, ...) {
#if DEBUG
    // TODO: critical section
    va_list args;
    va_start(args, msg);
    va_end(args);
    __print_allocs_summary(&alloc_os);
    __print_allocs_summary(&alloc_std);
    __print_tracked_allocs();
    // TODO: LOG_FATAL should result in panic in hal layer
    hal_sys_panic(code, msg, args);
#endif
}






//======== ALLOC ========//
#if TRACK_LARGEST_ALLOC
static mem_alloc_t *__find_largest_alloc(const allocator_t *allocator) {
    alloc_stats_t *stats = __unlock_stats(allocator);
    if (stats->largest_alloc == NULL) {
        len_t key_count = hashtable_get_count(&__allocs);
        void **keys = hashtable_get_keys(&__allocs);

        for (int i = 0; i < key_count; i++) {
            void *key = keys[i];
            if (key == NULL) {
                continue;
            }
            mem_alloc_t *alloc;
            if (hashtable_try_get(&__allocs, key, (void**)&alloc) && alloc != NULL) {
                if (stats->largest_alloc == NULL || alloc->size > stats->largest_alloc->size) {
                    stats->largest_alloc = alloc;
                }
            } else {
                error(CODE_KEY_NOT_FOUND, "!! failed to find allocation for key %p", key);
            }
        }
        free(keys);
    }
    return stats->largest_alloc;
}
#endif

static void *__std_alloc0(size_t size) {
    void *result = malloc(size);
    if (result != NULL) {
        memset(result, 0, size);
    }
    return result;
}

static void __track_alloc(const allocator_t *allocator, void *alloc_ptr, size_t size) {
    __initialize__(mem);

    __alloc_stats_add(__unlock_stats(allocator), size, 0);

    mem_alloc_t *alloc = alloc_ptr;
    // alloc data is stored before the ptr that is passed back to the user
    // since that is the only addr the user knows about, we need to translate
    // the addr to the actual alloc data and back
    void *usr_ptr = alloc_ptr + sizeof(mem_alloc_t);

    alloc->ptr = usr_ptr;
    alloc->size = size;
#if CAPS(CORE, TIME)
    alloc->time = get_ticks();
#else
    alloc->time = 0;
#endif

    if_try(hashtable_insert(&__allocs, alloc_ptr, alloc)) {
#if TRACK_LARGEST_ALLOC
        if (allocator->stats->largest_alloc == NULL || alloc->size > allocator->stats->largest_alloc->size) {
            __set_largest_alloc(__unlock_stats(allocator), alloc);
        }
#endif
#if MEMLOG_VERBOSE
        info("mem << alloc %p, size=%i, time=%lu, total=%d", usr_ptr, alloc->size, alloc->time, (__alloc_total - __free_total));
#endif
    } else {
        // place to set a break point to see the error occur
#if MEMDBG_RETRY
        try(hashtable_insert(&__allocs, alloc_ptr, alloc));
#endif
        hal_sys_panic(CODE_ALLOC_FAIL, "failed to insert allocation %p into hashtable", alloc_ptr);
    }
}

void *talloc(size_t size) {
    if (size == 0) { 
        return NULL;
    }
#if TRACK_ALLOCS
    void *alloc_ptr = malloc(size + sizeof(mem_alloc_t));
#else
    void *alloc_ptr = malloc(size);
#endif

    if (alloc_ptr != NULL) {
#if TRACK_ALLOCS
        __track_alloc(&alloc_os, alloc_ptr, size);
#endif
    } else {
        __mem_error(CODE_ALLOC_FAIL, "failed to allocate %i bytes", size);
        hal_sys_panic(CODE_ALLOC_FAIL, "failed to allocate %i bytes", size);
    }

#if TRACK_ALLOCS
    // alloc data is stored before the ptr
    return alloc_ptr + sizeof(mem_alloc_t);
#else
    return alloc_ptr;
#endif
}

void *tcalloc(size_t count, size_t size) {
    return talloc(size *  count);
}

static void *__os_alloc0(size_t size) {
    void *result = talloc(size);
    if (result != NULL) {
        memset(result, 0, size);
    }
    return result;
}

#if TRACK_ALLOCS
array_t *mem_get_allocs() {
    array_config_t args = ARRAY_CONFIG();
    debug_name_set(&args, "allocs");
    args.item_type.datatype = DATATYPE_PTR;
    args.capacity = hashtable_get_count(&__allocs);
    array_t *out_allocs = array_create(&args);
    void **keys = hashtable_get_keys(&__allocs);

    for (int i = 0; i < hashtable_get_count(&__allocs); i++) {
        void *key = keys[i];
        if (key == NULL) {
            continue;
        }
        mem_alloc_t *alloc;
        if (hashtable_try_get(&__allocs, key, (void**)&alloc) && alloc != NULL) {
            array_set(out_allocs, i, &alloc);
        } else {
            error(CODE_KEY_NOT_FOUND, "!! failed to find allocation for key %p", key);
        }
    }
    return out_allocs;
}

alloc_comparison_t *mem_compare_allocs(array_t *prev_allocs) {
    arraylist_config_t args = ARRAYLIST_CONFIG();
    args.item_type.datatype = DATATYPE_PTR;
    alloc_comparison_t *out_comparison = mem->alloc0(sizeof(alloc_comparison_t));
    out_comparison->added = arraylist_create(&args);
    out_comparison->removed = arraylist_create(&args);

    for (int i = 0; i < prev_allocs->count; i++) {
        mem_alloc_t *alloc = array_get(prev_allocs, i);
        if (alloc == NULL) {
            continue;
        }
        if (!hashtable_contains_key(&__allocs, alloc)) {
            arraylist_add(out_comparison->removed, &alloc);
        }
    }
    
    void **keys = hashtable_get_keys(&__allocs);
    for (int i = 0; i < hashtable_get_count(&__allocs); i++) {
        void *key = keys[i];
        if (key == NULL) {
            continue;
        }
        mem_alloc_t *alloc;
        if (hashtable_try_get(&__allocs, key, (void**)&alloc) && alloc != NULL) {
            if (!array_contains(prev_allocs, &alloc)) {
                arraylist_add(out_comparison->added, &alloc);
            }
        } else {
            error(CODE_KEY_NOT_FOUND, "!! failed to find allocation for key %p", key);
        }

    }
    return out_comparison;
}
#endif


//======== FREE ========//
static bool __free_alloc(const allocator_t *allocator, void *alloc_ptr, bool force) {
    mem_alloc_t *alloc = alloc_ptr;
    void *usr_ptr = alloc_ptr + sizeof(mem_alloc_t);
    if (alloc->ptr != usr_ptr) {
        if (force) {
            fatal(CODE_ALLOC_FAIL, "!! alloc %p, size=%i, time=%lu: ptr does not match usr_ptr: %p", 
                alloc->ptr, alloc->size, alloc->time, usr_ptr);
        }
        return false;
    }
    
    mem_alloc_t *hash_alloc;

    if (hashtable_try_get(&__allocs, alloc_ptr, (void**)&hash_alloc) && hash_alloc != NULL) {
        if (hash_alloc != alloc) {
            if (force) {
                __mem_error(CODE_FREE_FAIL, "!! alloc %p, size=%i, time=%lu: ptr does not match key: %p", 
                    hash_alloc->ptr, hash_alloc->size, hash_alloc->time, alloc_ptr);
            }
            return false;
        }

        __alloc_stats_add(__unlock_stats(allocator), 0, alloc->size);

        if_try(hashtable_delete(&__allocs, alloc_ptr)) {
#if TRACK_LARGEST_ALLOC
            if (allocator->stats->largest_alloc != NULL && allocator->stats->largest_alloc->ptr == alloc_ptr) {
            __set_largest_alloc(__unlock_stats(allocator), NULL);

                // find next largest alloc?
                __find_largest_alloc(allocator);
            }
#endif
        } else {
            if (force) {
                __mem_error(CODE_FREE_FAIL, "failed to remove allocation %p from hashtable", alloc_ptr);
            }
            return false;
        }

#if MEMLOG_VERBOSE
        info("mem >> free %p, size=%i, time=%lu, total=%d", 
            usr_ptr, alloc->size, alloc->time, (__alloc_total - __free_total));
#endif

        // alloc data is stored before the usr_ptr
        free(alloc_ptr);
    } else {
        if (force) {
            __free_alloc(allocator, alloc_ptr, false);
            __mem_error(CODE_FREE_FAIL, "failed to find allocation for %p", alloc_ptr);
        }
        return false;
    }
    return true;
}

bool try_free(void *usr_ptr) {
    if (usr_ptr != NULL) {
#if TRACK_ALLOCS
        // TODO: log warning or something here?
        void *alloc_ptr = usr_ptr - sizeof(mem_alloc_t);
        return __free_alloc(&alloc_os, alloc_ptr, false);
#else
        free(obj);
        return true;
#endif
    }
    return false;
}

void tfree(void *usr_ptr) {
    if (usr_ptr != NULL) {
#if TRACK_ALLOCS
        void *alloc_ptr = usr_ptr - sizeof(mem_alloc_t);
        __free_alloc(&alloc_os, alloc_ptr, true);
#else
        free(usr_ptr);
#endif
    } else {
        // TODO: panic here?
        error(CODE_NULL_REF, "attempted to free null pointer");
    }
}





//======== REALLOC ========//
static void *__std_realloc(void *ptr, size_t size) {
    if (ptr == NULL) {
        return malloc(size);
    } else {
        return realloc(ptr, size);
    }
}

static void *__std_realloc0(void *ptr, size_t size) {
    if (ptr == NULL) {
        return __std_alloc0(size);
    } else {
        warn("alloc_std does not support realloc0, using realloc instead. new memory is not guaranteed to be zeroed");
        void *result = realloc(ptr, size);
        // TODO: since we don't know the size of the previous allocation, we can't really safely
        // zero-out the new memory because we don't know where it starts.
        // is there any way to ask the standard malloc for the size of an alloc?
        // if (result != NULL) {
        //     memset(result, 0, size);
        // }
        return result;
    }
}

static void __replace_alloc(const allocator_t *allocator, void *alloc_ptr, void *new_alloc, size_t new_size, bool zero_new_mem) {
    // find new alloc whether it's the same or a new addr
    mem_alloc_t *alloc = new_alloc;

    // usr_ptr would have been based on the prev addr
    void *usr_ptr = alloc_ptr + sizeof(mem_alloc_t);
    if (alloc->ptr != usr_ptr) {
        fatal(CODE_ALLOC_FAIL, "!! alloc %p, size=%i, time=%lu: ptr does not match usr_ptr: %p", 
            alloc->ptr, alloc->size, alloc->time, usr_ptr);
    }
    
    mem_alloc_t *hash_alloc;

    // TODO: should first check if alloc_ptr == new_alloc, it true then do hash_try_get and update,
    // if false, skip ahead to hash_remove/insert to save a redundant lookup
    if (hashtable_try_get(&__allocs, alloc_ptr, (void**)&hash_alloc) && hash_alloc != NULL) {
        if (hash_alloc != alloc_ptr) {
            __mem_error(CODE_FREE_FAIL, "!! alloc %p, size=%i, time=%lu: ptr does not match key: %p", 
                hash_alloc->ptr, hash_alloc->size, hash_alloc->time, alloc_ptr);
        }

        long diff = new_size - alloc->size;
        ticks_t new_time = get_ticks();
        if (diff > 0) {
            __alloc_stats_add(__unlock_stats(allocator), diff, 0);
        } else {
            __alloc_stats_add(__unlock_stats(allocator), 0, -diff);
        }

        if (alloc_ptr == new_alloc) {
            // addr stayed the same, update existing alloc
#if MEMLOG_VERBOSE
            info("mem >> realloc update %p, from_size=%i, to_size=%i, time=%lu, elapsed=%lu, total=%d", 
                usr_ptr, alloc->size, new_size, new_time, new_time - alloc->time, (__alloc_total - __free_total));
#endif

            if (zero_new_mem) {
                size_t diff = new_size - alloc->size;
                if (diff > 0) {
                    memset(alloc_ptr + alloc->size, 0, diff);
#if MEMLOG_VERBOSE
                    info("mem >> zero %p, from=%p, to=%p, size=%i, time=%lu", 
                        alloc_ptr, alloc_ptr + alloc->size, alloc_ptr + alloc->size + diff, diff, new_size, new_time);
#endif
                }
            }

            alloc->size = new_size;
#if CAPS(CORE, TIME)
            alloc->time = get_ticks();
#else
            alloc->time = 0;
#endif
        } else {
            // address changed, update alloc data and re-insert into table
            void *new_usr_ptr = new_alloc + sizeof(mem_alloc_t);

#if MEMLOG_VERBOSE
            info("mem >> realloc changed %p to %p, from_size=%i, to_size=%i, time=%lu, elapsed=%lu, total=%d", 
                usr_ptr, new_usr_ptr, alloc->size, new_size, new_time, new_time - alloc->time, (__alloc_total - __free_total));
#endif

            // remove old alloc, insert new alloc
            if_not_try(hashtable_delete(&__allocs, alloc_ptr)) {
                fatal(CODE_FREE_FAIL, "failed to remove allocation %p from hashtable", alloc_ptr);
            }

            // re-use same alloc because it should now be located at the beginning of
            // the new memory block, just update and re-insert it into table
            if (zero_new_mem) {
                size_t diff = new_size - alloc->size;
                if (diff > 0) {
                    memset(new_usr_ptr + alloc->size, 0, diff);
                }
#if MEMLOG_VERBOSE
                info("mem >> zero %p, from=%p, to=%p, size=%i, time=%lu", 
                    new_alloc, new_alloc + alloc->size, new_alloc + alloc->size + diff, diff, new_size, new_time);
#endif
            }

            alloc->size = new_size;
            alloc->ptr = new_usr_ptr;
#if CAPS(CORE, TIME)
            alloc->time = new_time;
#else
            alloc->time = 0;
#endif

            // alloc data is stored before the usr_ptr
            if (hashtable_insert(&__allocs, new_alloc, alloc) == CODE_SUCCESS) {
#if TRACK_LARGEST_ALLOC
                if (allocator->stats->largest_alloc == NULL || alloc->size > allocator->stats->largest_alloc->size) {
                    __set_largest_alloc(__unlock_stats(allocator), alloc);
                }
#endif
            } else {
                // to allow debugging, try again
                if (hashtable_insert(&__allocs, new_alloc, alloc) == CODE_SUCCESS) {
                    __mem_error(CODE_ALLOC_FAIL, "failed to insert allocation %p into hashtable", new_alloc);
                }
                __mem_error(CODE_ALLOC_FAIL, "failed to insert allocation %p into hashtable", new_alloc);
            }
        }
    } else {
        // to allow debugging, try again
        hashtable_try_get(&__allocs, alloc_ptr, (void**)&hash_alloc);
        // throw error either way, outcome shouldn't be different
        __mem_error(CODE_KEY_NOT_FOUND, "!! failed to find allocation for key %p", alloc_ptr);            
    }
}

void *__os_realloc(const allocator_t *allocator, void *usr_ptr, size_t size, bool zero_new_mem) {
    if (usr_ptr == NULL) {
        if (zero_new_mem) {
            return __os_alloc0(size);
        } else {
            return talloc(size);
        }
    } else {
#if TRACK_ALLOCS
        // alloc data is stored before the ptr
        void *alloc_ptr = usr_ptr - sizeof(mem_alloc_t);
        void *new_alloc = realloc(alloc_ptr, size + sizeof(mem_alloc_t));
        // alloc_ptr = usr_ptr - sizeof(mem_alloc_t);

        if (new_alloc != NULL) {
            __replace_alloc(allocator, alloc_ptr, new_alloc, size, zero_new_mem);
            return new_alloc + sizeof(mem_alloc_t);
        } else {
            __mem_error(CODE_ALLOC_FAIL, "failed to reallocate %p to %i bytes", usr_ptr, size);
        }
        return new_alloc;
#else
        return realloc(usr_ptr, size);
#endif
    }
}

static void *__os_realloc0(void *ptr, size_t new_size) {
    return __os_realloc(&alloc_os, ptr, new_size, true);
}

void *trealloc(void *obj, size_t size) {
    return __os_realloc(&alloc_os, obj, size, false);
}

bool try_realloc(void **obj, size_t size) {
    void *result = trealloc(*obj, size);
    if (result != NULL) {
        *obj = result;
        return true;
    }
    return false;
}



static code_t __verify_mem_bounds(void *ptr, size_t size, mem_alloc_t **out_alloc) {
    if ((uint32_t)ptr < BOARD_RAM_START || (uint32_t)ptr > BOARD_RAM_END) {
        // not in RAM, can't be valid
        return CODE_INVALID_DATA;
    }
    if ((uint32_t)ptr > BOARD_RAM_START && (uint32_t)ptr < (BOARD_RAM_START + __STATIC_MEM_ALLOCD)) {
        // static memory, can't be a valid alloc
        return CODE_SUCCESS;
    }
    if ((uint32_t)ptr >= BOARD_STACK_START && (uint32_t)(ptr + size) <= BOARD_STACK_END) {
        // stack memory, no need/way to check that it is a valid alloc
        return CODE_SUCCESS;
    }
    
    iterator_t it;
    if_not_try(hashtable_get_iterator(&__allocs, &it, ITERATOR_DIR_FORWARD)) {
        return false;
    }
    
    while (iterator_next(&it)) {
        mem_alloc_t *alloc = (mem_alloc_t *)it.current;
        if (alloc->ptr == NULL) {
            continue;
        }
        if (ptr >= alloc->ptr && ptr < alloc->ptr + alloc->size) {
            if (ptr + size > alloc->ptr + alloc->size) {
                return CODE_OUT_OF_BOUNDS;
            } else {
                if (out_alloc != NULL) {
                    *out_alloc = alloc;
                }
                return CODE_SUCCESS;
            }
        }
    }
    return CODE_NOT_FOUND;
}



//======== mem->ccpy ========//
static void *__os_ccpy(void *dest, const void *src, int terminator, size_t len) {
    // TODO: determine if dest addr is heap or stack, don't verify if it's stack
    mem_alloc_t *alloc = NULL;
    code_t result = __verify_mem_bounds(dest, len, &alloc);
    if (result == CODE_SUCCESS) {
        return memccpy(dest, src, terminator, len);
    } else if (result == CODE_OUT_OF_BOUNDS) {
        __mem_error(CODE_OUT_OF_BOUNDS, "__os_ccpy: dest mem range %p - %p starts within alloc %p - %p, but ends out of bounds", dest, dest + len, alloc->ptr, alloc->ptr + alloc->size);
    } else if (result == CODE_NOT_FOUND) {
        __mem_error(CODE_NOT_FOUND, "__os_ccpy: dest mem range %p - %p not found in allocs", dest, dest + len);
    } else {
        __mem_error(CODE_INVALID_DATA, "__os_ccpy: unexpected error %i", result);
    }
    return NULL;
}

static void *__std_ccpy(void *dest, const void *src, int terminator, size_t len) {
    return mem->ccpy(dest, src, terminator, len);
}




//======== STRDUP ========//
static char *tstrdup(const char *src) {
    if (src == NULL) {
        return NULL;
    }
    size_t len = strlen(src);
    if (len == 0 || src[0] == '\0') {
        return NULL;
    }
    char *result = talloc(len + 1);
    memcpy(result, src, len);
    result[len] = '\0';
    return result;
}

static char *tstrndup(const char *src, size_t size) {
    if (src == NULL) {
        return NULL;
    }
    size_t len = strnlen(src, size);
    if (len == 0 || src[0] == '\0') {
        return NULL;
    }
    char *result = talloc(len + 1);
    memcpy(result, src, len);
    result[len] = '\0';
    return result;
}






//======== STATISTICS ========//
void allocator_update_frame(const allocator_t *allocator, frame_t frame) {
#if CFG_USR_PRINT_FRAME_ALLOCS
    alloc_stats_t *stats = __unlock_stats(allocator);
    if (allocator->stats->last_frame.available > 0) {
        size_t available = __alloc_stats_available(stats);
        int diff = allocator->stats->last_frame.available - available;

        if (diff > 0) {
            // allocd
            info("frame[%u]: %i bytes ALLOCD, %u bytes available", frame, diff, available);
        } else if (diff < 0) {
            // freed
            info("frame[%u]: %d bytes FREED, %u bytes available", frame, diff, available);
        }
    }

    __alloc_stats_update_frame(stats);
#endif
}

size_t allocator_available(const allocator_t *allocator) {
    return __alloc_stats_available(__unlock_stats(allocator));
}

size_t mem_available() {
    // TODO: aggregate all allocators
    return __INIT_FREE - (__STATIC_MEM_ALLOCD + alloc_os.stats->total.allocd + alloc_std.stats->total.allocd);
}

void mem_update_frame(frame_t frame) {
    allocator_update_frame(&alloc_os, frame);
    allocator_update_frame(&alloc_std, frame);
}


//======== COPY ========//
static void *__os_memcpy(void *dst, const void *src, size_t len) {
    // TODO: anything to do here for tracking?
    // what if we are overwriting an existing mem_alloc?
    return memcpy(dst, src, len);
}

static void *__os_memset(void *dst, int value, size_t len) {
    // TODO: anything to do here for tracking?
    // what if we are overwriting an existing mem_alloc?
    return memset(dst, value, len);
}

static void *__os_memmove(void *dst, const void *src, size_t len) {
    // TODO: anything to do here for tracking?
    // what if we are overwriting an existing mem_alloc?
    return memmove(dst, src, len);
}




//======== ALLOCATORS ========//
const allocator_t alloc_std = {
    .stats = &__std_stats,
    .alloc = malloc,
    .alloc0 = __std_alloc0,
    .free = free,
    .try_free = try_free,
    .realloc = __std_realloc,
    // TODO: realloc0 - since we don't know the size of the previous allocation, we can't really safely
    // zero-out the new memory because we don't know where it starts.
    // is there any way to ask the standard malloc for the size of an alloc?
    .realloc0 = NULL,
    .calloc = calloc,
    .strdup = strdup,
    .strndup = strndup,
    .cpy = memcpy,
    .ccpy = memccpy,
    .set = memset,
    .move = memmove,
};

const allocator_t alloc_os = {
    .stats = &__os_stats,
    .alloc = talloc,
    .alloc0 = __os_alloc0,
    .free = tfree,
    .try_free = try_free,
    .realloc = trealloc,
    .realloc0 = __os_realloc0,
    .calloc = tcalloc,
    .strdup = tstrdup,
    .strndup = tstrndup,
    .cpy = __os_memcpy,
    .ccpy = __os_ccpy,
    .set = __os_memset,
    .move = __os_memmove,
};

// TODO: should just be a copy of alloc_os...
// allocator_t *mem = (allocator_t*)&alloc_os;
const allocator_t *mem = &alloc_os;

void mem_set_def_allocator(const allocator_t *allocator) {
    mem = allocator;
}


// static component_log_t __log;
// TODO: keep stats per allocator? or global stats?
// stats = &alloc_os.stats;



static void __alloc_stats_init(alloc_stats_t *stats) {
    // TODO: not sure why the __INIT_FREE macro above is not working...
    size_t init_free = __INIT_FREE;

    stats->total.alloc_count = 0;
    stats->total.free_count = 0;
    stats->total.allocd = 0;
    stats->total.freed = 0;
    stats->total.available = init_free;

    stats->frame.alloc_count = 0;
    stats->frame.free_count = 0;
    stats->frame.allocd = 0;
    stats->frame.freed = 0;
    stats->frame.available = init_free;

    stats->last_frame.alloc_count = 0;
    stats->last_frame.free_count = 0;
    stats->last_frame.allocd = 0;
    stats->last_frame.freed = 0;
    stats->last_frame.available = init_free;

#if TRACK_LARGEST_ALLOC
    stats->largest_alloc = NULL;
#endif
}

static void __alloc_stats_update_frame(alloc_stats_t *stats) {
    stats->last_frame.alloc_count = stats->frame.alloc_count;
    stats->last_frame.free_count = stats->frame.free_count;
    stats->last_frame.allocd = stats->frame.allocd;
    stats->last_frame.freed = stats->frame.freed;
    stats->last_frame.available = stats->frame.available;

    stats->frame.alloc_count = 0;
    stats->frame.free_count = 0;
    stats->frame.allocd = 0;
    stats->frame.freed = 0;
    stats->frame.available = stats->total.available;
}

static void __alloc_stats_add(alloc_stats_t *stats, size_t allocd, size_t freed) {
    if (allocd > stats->total.available) {
        __mem_error(CODE_ALLOC_FAIL, "!! allocd %i > available %i", allocd, stats->total.available);
    }
    if (freed > stats->total.allocd) {
        __mem_error(CODE_ALLOC_FAIL, "!! freed %i > available %i", freed, stats->total.available);
    }
    
    stats->total.alloc_count += (allocd > 0) ? 1 : 0;
    stats->total.allocd += allocd;
    stats->total.available -= allocd;
    stats->total.free_count += (freed > 0) ? 1 : 0;
    stats->total.freed += freed;
    stats->total.available += freed;

    stats->frame.alloc_count += (allocd > 0) ? 1 : 0;
    stats->frame.allocd += allocd;
    stats->frame.available -= allocd;
    stats->frame.free_count += (freed > 0) ? 1 : 0;
    stats->frame.freed += freed;
    stats->frame.available += freed;
}

static len_t __alloc_stats_available(alloc_stats_t *stats) {
    return __INIT_FREE - (stats->total.allocd - stats->total.freed);
}

// static const alloc_stats_t *__stats() {
//     if (mem == NULL) {
//         return &alloc_os.stats;
//     } else {
//         return &mem->stats;
//     }
// }

//======== INITIALIZER ========//
__initializer__(mem,
    if (hashtable_is_initialized(&__allocs)) {
        fatal(CODE_INVALID_STATE, "allocators already initialized");
    }

    // log_config_t log_config = LOG_CONFIG();
    // log_config.threshold = LOG_VERBOSE;
    // component_log_init(&__log, &mem, "mem", &log_config);
    
    hashtable_config_t config = HASHTABLE_CONFIG();
    debug_name_set(&config, "mem_allocs");
    config.key_type = HASHTABLE_KEY_PTR;
    // use std alloc functions since os_alloc functions rely on this hashtable
    config.mem = (allocator_t*)&alloc_std;
    hashtable_init(&__allocs, &config);
    debug("mem initialized, using default allocator: alloc_os");
    mem_set_def_allocator(&alloc_os);
    __alloc_stats_init(__unlock_stats(&alloc_os));
    __alloc_stats_init(__unlock_stats(&alloc_std));
)