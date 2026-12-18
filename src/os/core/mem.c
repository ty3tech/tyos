#include "t3_common.h"
#include "t3/mem.h"
#include "t3/hal/sys.h"
#include "t3/core/mem.h"
#include "t3/core/log.h"
#include "t3/containers/hashtable.h"
#include "t3/containers/array.h"
#include <stdarg.h>
#if HAL_CAPS(MULTICORE)
#include "t3/hal/cpu.h"
#endif

// .data + .bss
// #define __STATIC_MEM_ALLOCD 51804
// .text
// #define __STATIC_FLASH_ALLOCD 326788

volatile static const size_t __STATIC_MEM_ALLOCD = 0;
volatile static const size_t __STATIC_FLASH_ALLOCD = 0;

#define __INIT_FREE (BOARD_RAM_SIZE - __STATIC_MEM_ALLOCD)
#define __BOARD_HEAP_START (BOARD_RAM_START + __STATIC_MEM_ALLOCD)
#define __BOARD_HEAP_END BOARD_STACK_START

static initialization_status_t __mem_init_status = INITIALIZATION_STATUS_UNINITIALIZED;
#define MEM_INITIALIZED (__mem_init_status == INITIALIZATION_STATUS_INITIALIZED)

const allocator_t alloc_os;
const allocator_t alloc_std;
static alloc_stats_t __os_stats;
static alloc_stats_t __std_stats;
// static const alloc_stats_t *__stats();

#if TRACK_ALLOCS
// TODO: is it necessary to store these in a hash? 
// or can we simply look for the mem_alloc based of the ptr
// and know whether it's valid or not? i.e. if the mem_alloc has the ptr it's valid
static hashtable_t __allocs = {0};
#endif

static len_t __alloc_stats_available(alloc_stats_t *stats);
static void __alloc_stats_add(alloc_stats_t *stats, size_t allocd, size_t freed);
static void __alloc_stats_update_frame(alloc_stats_t *stats);
static void *__os_memset(void *dst, int value, size_t len);

// says who is running, see mem_set_owner_provider
static mem_owner_provider_t __owner_provider = NULL;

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

#define ALLOC_PTR(_usr_ptr) ((void *)_usr_ptr - sizeof(mem_alloc_t))
#define USR_PTR(_alloc_ptr) ((void *)_alloc_ptr + sizeof(mem_alloc_t))
#define ALLOC_PTR_KEY(_alloc_ptr) ((void *)_alloc_ptr)
#define USR_PTR_KEY(_usr_ptr) ALLOC_PTR(_usr_ptr)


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

#if TRACK_ALLOCS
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
#endif

static void __mem_error(code_t code, char *msg, ...) {
#if DEBUG
    // TODO: critical section
    va_list args;
    va_start(args, msg);
    va_end(args);
    __print_allocs_summary(&alloc_os);
    __print_allocs_summary(&alloc_std);
    // __print_tracked_allocs();
    // TODO: LOG_FATAL should result in panic in hal layer
#if PANIC_ON_MEM_ERRORS
    fatal(code, msg, args);
#else
    error(code, msg, args);
#endif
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
        void *set_result = alloc_std.set(result, 0, size);

        if (set_result != result) {
            __mem_error(CODE_ALLOC_FAIL, "!! failed to set memory to zero, alloc_std.set returned %p, malloc returned %p", set_result, result);
        }
    }
    return result;
}

#if TRACK_ALLOCS
static void __track_alloc(const allocator_t *allocator, mem_alloc_t *alloc, size_t size) {
    if (!MEM_INITIALIZED) {
        __mem_error(CODE_UNINITIALIZED, "!! memory not initialized");
        return;
    }

    __alloc_stats_add(__unlock_stats(allocator), size, 0);

    // alloc data is stored before the ptr that is passed back to the user
    // since that is the only addr the user knows about, we need to translate
    // the addr to the actual alloc data and back
    usr_ptr_t usr_ptr = USR_PTR(alloc);

    void *key = ALLOC_PTR_KEY(alloc);

    alloc->ptr = usr_ptr;
    alloc->size = size;
#if CAPS(CORE, TIME)
    alloc->time = get_ticks();
#else
    alloc->time = 0;
#endif
#if MEM_TRACK_CPU_CORE
    alloc->cpu_core = hal_cpu_get_core_num();
#endif
    alloc->owner = __owner_provider != NULL ? __owner_provider() : NULL;
    alloc->flags = 0;

    // tracked allocs are stored in a hashtable keyed by the addr of the mem_alloc struct,
    // not the user ptr
    // TODO: this storage is a bit redundant, we are storing the same data twice
    // the hashtable is keyed by the alloc ptr, and the alloc is also the value so it's 
    // the same ptr in the end. could this be simplified? maybe a simpler/lighter structure to store them?
    if_try(hashtable_insert(&__allocs, key, alloc)) {
#if TRACK_LARGEST_ALLOC
        if (allocator->stats->largest_alloc == NULL || alloc->size > allocator->stats->largest_alloc->size) {
            __set_largest_alloc(__unlock_stats(allocator), alloc);
        }
#endif
#if MEMLOG_VERBOSE
        info("mem << alloc %p, size=%i, time=%lu, total=%d", usr_ptr, alloc->size, alloc->time, (__alloc_total - __free_total));
#endif
    } else {
#if MEMDBG_RETRY
        // place to set a break point to see the error occur
        try(hashtable_insert(&__allocs, key, alloc));
#endif
        __mem_error(CODE_ALLOC_FAIL, "failed to insert allocation %p into hashtable", alloc);
    }
}
#endif

usr_ptr_t __os_malloc(size_t size) {
    if (size == 0) { 
        return NULL;
    }
#if TRACK_ALLOCS
    mem_alloc_t *alloc = malloc(size + sizeof(mem_alloc_t));
#else
    void *alloc = malloc(size);
#endif

    if (alloc != NULL) {
#if TRACK_ALLOCS
        __track_alloc(&alloc_os, alloc, size);
#endif
    } else {
        __mem_error(CODE_ALLOC_FAIL, "failed to allocate %i bytes", size);
        hal_sys_panic(CODE_ALLOC_FAIL, "failed to allocate %i bytes", size);
    }

#if TRACK_ALLOCS
    // alloc data is stored before the ptr
    return alloc->ptr;
#else
    return alloc;
#endif
}

static usr_ptr_t __os_calloc(size_t count, size_t size) {
    return __os_malloc(size *  count);
}

static usr_ptr_t __os_alloc0(size_t size) {
    usr_ptr_t result = __os_malloc(size);
    if (result != NULL) {
        void *memset_result = __os_memset(result, 0, size);

        if (memset_result == NULL || memset_result != result) {
            __mem_error(CODE_ALLOC_FAIL, "!! failed to set memory to zero, __os_memset returned %p, malloc returned %p", memset_result, result);
        }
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
#if TRACK_ALLOCS
static bool __free_alloc(const allocator_t *allocator, usr_ptr_t usr_ptr, bool force) {
    mem_alloc_t *alloc = ALLOC_PTR(usr_ptr);
    void *key = ALLOC_PTR_KEY(alloc);
    // void *usr_ptr = alloc_ptr + sizeof(mem_alloc_t);
    if (alloc->ptr != usr_ptr) {
        if (force) {
            fatal(CODE_ALLOC_FAIL, "!! alloc %p, size=%i, time=%lu: ptr does not match usr_ptr: %p", 
                alloc->ptr, alloc->size, alloc->time, usr_ptr);
        }
        return false;
    }

#if MEM_TRACK_CPU_CORE
    if (alloc->cpu_core != hal_cpu_get_core_num()) {
        if (force) {
            __mem_error(CODE_FREE_FAIL, "!! __free_alloc: alloc %p, size=%i, time=%lu, core=%i: alloc was not allocated on this core: %i", 
                alloc->ptr, alloc->size, alloc->time, alloc->cpu_core, hal_cpu_get_core_num());
        }
        return false;
    }
#endif
    
    mem_alloc_t *hash_alloc;

    if (hashtable_try_get(&__allocs, key, (void**)&hash_alloc) && hash_alloc != NULL) {
        if (hash_alloc != alloc) {
            if (force) {
                __mem_error(CODE_FREE_FAIL, "!! alloc %p, size=%i, time=%lu: ptr does not match key: %p", 
                    hash_alloc->ptr, hash_alloc->size, hash_alloc->time, key);
            }
            return false;
        }

        __alloc_stats_add(__unlock_stats(allocator), 0, alloc->size);

        if_try(hashtable_delete(&__allocs, key)) {
#if TRACK_LARGEST_ALLOC
            if (allocator->stats->largest_alloc != NULL && allocator->stats->largest_alloc->ptr == key) {
            __set_largest_alloc(__unlock_stats(allocator), NULL);

                // find next largest alloc?
                __find_largest_alloc(allocator);
            }
#endif
        } else {
            if (force) {
#if MEMDBG_RETRY
                // place to set a break point to see the error occur
                __free_alloc(allocator, usr_ptr, false);
#endif
                __mem_error(CODE_FREE_FAIL, "failed to remove allocation %p from hashtable", alloc);
            }
            return false;
        }

#if MEMLOG_VERBOSE
        info("mem >> free %p, size=%i, time=%lu, total=%d", 
            usr_ptr, alloc->size, alloc->time, (__alloc_total - __free_total));
#endif

        // alloc data is stored before the usr_ptr
        free(alloc);
    } else {
        if (force) {
#if MEMDBG_RETRY
            // place to set a break point to see the error occur
            __free_alloc(allocator, usr_ptr, false);
#endif
            mem_alloc_t *closest_alloc;
            size_t closest_dist = 0xFFFFFFFF;
            iterator_t itr;
            hashtable_get_iterator(&__allocs, &itr, ITERATOR_TARGET_ITEM_VALUE, ITERATOR_TARGET_CONTAINER_ITEM, ITERATOR_DIR_FORWARD);
            while (iterator_next(&itr)) {
                mem_alloc_t *existing = itr.current;
                if (existing == NULL) {
                    continue;
                }
                
                if (existing == alloc ||
                    existing == usr_ptr ||
                    existing->ptr == usr_ptr ||
                    existing->ptr == alloc ||
                    existing->ptr == alloc->ptr) {
                    __mem_error(CODE_FREE_FAIL, "!! alloc %p, size=%i, time=%lu: found in hash but not in hashtable", 
                        alloc->ptr, alloc->size, alloc->time);
                } else {
                    int dist = abs((long)alloc - (long)alloc);
                    if (dist < closest_dist) {
                        closest_dist = dist;
                        closest_alloc = alloc;
                    }
                }
            }

            info("!! alloc %p, size=%i, time=%lu: closest alloc %p, size=%i, time=%lu | diff=%i", 
                usr_ptr, alloc->size, alloc->time, closest_alloc->ptr, closest_alloc->size, closest_alloc->time, closest_dist);
            
            __mem_error(CODE_FREE_FAIL, "failed to find allocation for %p", alloc);
        }
        return false;
    }
    return true;
}
#endif

static bool __os_try_free(usr_ptr_t usr_ptr) {
    if (usr_ptr != NULL) {
#if TRACK_ALLOCS
        // TODO: log warning or something here?
        return __free_alloc(&alloc_os, usr_ptr, false);
#else
        free(usr_ptr);
        return true;
#endif
    }
    return false;
}

void __os_free(usr_ptr_t usr_ptr) {
    if (usr_ptr != NULL) {
#if TRACK_ALLOCS
        __free_alloc(&alloc_os, usr_ptr, true);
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

static bool __std_try_realloc(void *ptr, size_t size, bool zero_new_mem, ptr_t *reallocd_mem) {
    if (ptr == NULL) {
        return false;
    } else {
        if (zero_new_mem) {
            __mem_error(CODE_UNSUPPORTED, "!! alloc_std does not support realloc0, using realloc instead. new memory is not guaranteed to be zeroed");
            return false;
        }
        
        void *result = realloc(ptr, size);
        if (result != NULL) {
            
            if (reallocd_mem != NULL) {
                *reallocd_mem = result;
            }
            return true;
        } else {
            return false;
        }
    }
}

#if TRACK_ALLOCS
static void __replace_alloc(const allocator_t *allocator, mem_alloc_t *old_alloc, mem_alloc_t *new_alloc, size_t new_size, bool zero_new_mem) {
    // find new alloc whether it's the same or a new addr
    // mem_alloc_t *alloc = new_alloc;
    if (new_alloc == old_alloc) {
        new_alloc->size = new_size;
#if CAPS(CORE, TIME)
        new_alloc->time = get_ticks();
#endif
    }

    usr_ptr_t new_usr_ptr = USR_PTR(new_alloc);
    if (new_alloc->ptr != old_alloc->ptr) {
        // this would mean that the new_alloc did not have the mem_alloc data copied over, or it is an incorrect pointer altogether
        fatal(CODE_ALLOC_FAIL, "!! alloc %p, size=%i, time=%lu: ptr does not match new_usr_ptr: %p", 
            new_alloc->ptr, new_alloc->size, new_alloc->time, new_usr_ptr);
    }

#if MEM_TRACK_CPU_CORE
    if (new_alloc->cpu_core != hal_cpu_get_core_num()) {
        __mem_error(CODE_FREE_FAIL, "!! __replace_alloc: alloc %p, size=%i, time=%lu, core=%i: alloc was not allocated on this core: %i", 
            new_alloc->ptr, new_alloc->size, new_alloc->time, new_alloc->cpu_core, hal_cpu_get_core_num());
        return;
    }
#endif
    
    mem_alloc_t *hash_alloc;
    void *old_key = ALLOC_PTR_KEY(old_alloc);

    // TODO: should first check if old_alloc == new_alloc, it true then do hash_try_get and update,
    // if false, skip ahead to hash_remove/insert to save a redundant lookup
    if (hashtable_try_get(&__allocs, old_key, (void**)&hash_alloc) && hash_alloc != NULL) {
        if (hash_alloc != old_alloc) {
            __mem_error(CODE_FREE_FAIL, "!! alloc %p, size=%i, time=%lu: ptr does not match key: %p", 
                hash_alloc->ptr, hash_alloc->size, hash_alloc->time, old_alloc);
        }

        long diff = new_size - old_alloc->size;
        ticks_t new_time = get_ticks();
        if (diff > 0) {
            __alloc_stats_add(__unlock_stats(allocator), diff, 0);
        } else {
            __alloc_stats_add(__unlock_stats(allocator), 0, -diff);
        }

        if (old_alloc == new_alloc) {
            // addr stayed the same, update existing alloc
#if MEMLOG_VERBOSE
            info("mem >> realloc update %p, from_size=%i, to_size=%i, time=%lu, elapsed=%lu, total=%d", 
                new_usr_ptr, new_alloc->size, new_size, new_time, new_time - new_alloc->time, (__alloc_total - __free_total));
#endif

            new_alloc->size = new_size;
#if CAPS(CORE, TIME)
            new_alloc->time = get_ticks();
#else
            new_alloc->time = 0;
#endif

            if (zero_new_mem) {
                size_t diff = new_size - old_alloc->size;
                if (diff > 0) {
                    __os_memset(old_alloc + old_alloc->size, 0, diff);
#if MEMLOG_VERBOSE
                    info("mem >> zero %p, from=%p, to=%p, size=%i, time=%lu", 
                        old_alloc, old_alloc + new_alloc->size, old_alloc + new_alloc->size + diff, diff, new_size, new_time);
#endif
                }
            }
        } else {
            // address changed, update alloc data and re-insert into table
            void *new_usr_ptr = USR_PTR(new_alloc);

#if MEMLOG_VERBOSE
            info("mem >> realloc changed %p to %p, from_size=%i, to_size=%i, time=%lu, elapsed=%lu, total=%d", 
                new_usr_ptr, new_usr_ptr, new_alloc->size, new_size, new_time, new_time - new_alloc->time, (__alloc_total - __free_total));
#endif

            // remove old alloc, insert new alloc
            // this does not free the old alloc, that is the responsibility of the caller
            if_not_try(hashtable_delete(&__allocs, old_key)) {
                fatal(CODE_FREE_FAIL, "failed to remove allocation %p from hashtable", old_alloc);
            }

            new_alloc->size = new_size;
            new_alloc->ptr = new_usr_ptr;
#if CAPS(CORE, TIME)
            new_alloc->time = new_time;
#else
            new_alloc->time = 0;
#endif

            void *new_key = ALLOC_PTR_KEY(new_alloc);

            // alloc data is stored before the new_usr_ptr
            if (hashtable_insert(&__allocs, new_key, new_alloc) == CODE_SUCCESS) {
#if TRACK_LARGEST_ALLOC
                if (allocator->stats->largest_alloc == NULL || new_alloc->size > allocator->stats->largest_alloc->size) {
                    __set_largest_alloc(__unlock_stats(allocator), new_alloc);
                }
#endif
                // re-use same alloc because it should now be located at the beginning of
                // the new memory block, just update and re-insert it into table
                if (zero_new_mem) {
                    size_t diff = new_size - old_alloc->size;
                    if (diff > 0) {
                        __os_memset(new_usr_ptr + old_alloc->size, 0, diff);
                    }
    #if MEMLOG_VERBOSE
                    info("mem >> zero %p, from=%p, to=%p, size=%i, time=%lu", 
                        new_alloc, new_alloc + new_alloc->size, new_alloc + new_alloc->size + diff, diff, new_size, new_time);
    #endif
                }
            } else {
                // to allow debugging, try again
                if (hashtable_insert(&__allocs, new_key, new_alloc) == CODE_SUCCESS) {
                    __mem_error(CODE_ALLOC_FAIL, "failed to insert allocation %p into hashtable", new_alloc);
                }
                __mem_error(CODE_ALLOC_FAIL, "failed to insert allocation %p into hashtable", new_alloc);
            }
        }
    } else {
        // to allow debugging, try again
        hashtable_try_get(&__allocs, old_key, (void**)&hash_alloc);
        // throw error either way, outcome shouldn't be different
        __mem_error(CODE_KEY_NOT_FOUND, "!! failed to find allocation for key %p", old_alloc);            
    }
}
#endif

static mem_alloc_t *__realloc(usr_ptr_t usr_ptr, size_t new_size, bool zero_new_mem, bool free_old_alloc) {
    if (usr_ptr == NULL) {
        // shouldn't be reaching here, but if we do, handle it gracefully
        if (new_size == 0) {
            return NULL; // realloc(NULL, 0) is implementation-defined, but we return NULL for consistency
        }
        // realloc(NULL, size) is equivalent to malloc(size)
        return __os_malloc(new_size);
    }

    mem_alloc_t *old_alloc = ALLOC_PTR(usr_ptr);

    if (old_alloc->ptr != usr_ptr) {
        __mem_error(CODE_ALLOC_FAIL, "__realloc: alloc %p, size=%i, time=%lu: ptr does not match usr_ptr: %p", 
            old_alloc->ptr, old_alloc->size, old_alloc->time, usr_ptr);
        return NULL;
    }

    if (new_size == old_alloc->size) {
        return old_alloc; // no need to realloc if the size is the same
    } else {
        // TODO: this function does not handle properly shrinking or expanding the memory alloc in-place,
        // it simply allocates a new block and copies the old data over whether it is shrinking or expanding.
        // this is not ideal, but it is a simple implementation that works for most cases if std realloc 
        // does not suffice for some reason.
        
        usr_ptr_t new_usr_ptr = __os_malloc(new_size);

        if (new_usr_ptr == NULL) {
            __mem_error(CODE_ALLOC_FAIL, "__realloc: failed to allocate %i bytes for realloc", new_size);
            return NULL;
        }

        mem_alloc_t *new_alloc = ALLOC_PTR(new_usr_ptr);

        if (new_alloc->ptr != new_usr_ptr || new_alloc->size != new_size) {
            __mem_error(CODE_ALLOC_FAIL, "__realloc: alloc %p, size=%i, time=%lu: ptr does not match usr_ptr: %p", 
                new_alloc->ptr, new_alloc->size, new_alloc->time, new_usr_ptr);
            return NULL;
        }
        
        // we should only need to copy the memory if the new allocation is different from the old one
        // otherwise, the realloc simply extended the existing allocation
        // also, only copy if the new size is actually larger than the old size, otherwise this 
        // was a "shrink" operation and we don't need to copy anything, instead we're truncating
        if (new_alloc != old_alloc && new_size > old_alloc->size) {
            void *result = alloc_os.cpy(new_usr_ptr, usr_ptr, old_alloc->size);
            if (result != new_usr_ptr) {
                __mem_error(CODE_ALLOC_FAIL, "__realloc: failed to copy memory from %p to %p", usr_ptr, new_usr_ptr);
                __os_free(new_usr_ptr);
                return NULL;
            }
        }

        if (zero_new_mem && new_size > old_alloc->size) {
            // zero out only the new memory
            size_t diff = new_size - old_alloc->size;
            if (diff > 0) {
                __os_memset(new_usr_ptr + old_alloc->size, 0, diff);
            }
        }

        // only free if specified, AND if the new allocation is actually different from the old one
        if (new_alloc != old_alloc && free_old_alloc) {
            // should be no need to update the alloc data, since __os_alloc (above) creates a new alloc
            // with the relevant data already set, so we should be safe to free the old alloc now

            // we use the std free function, because if we call __free_alloc, it will remove the alloc
            // from the hashtable, which we don't want to do yet, since we still need to update the hashtable
            // with the new alloc data inside __replace_alloc. so if free_old_alloc is true, we will
            // only free the memory, but not remove the alloc from the hashtable yet.
            // alloc_std.free(old_alloc);
            if (!__os_try_free(usr_ptr)) {
                // if we failed to free the old alloc, we should still return the new alloc
                __mem_error(CODE_FREE_FAIL, "__realloc: failed to free old allocation %p", old_alloc);
            }

            return new_alloc;
        }
    }
}

static usr_ptr_t __do_realloc(const allocator_t *allocator, usr_ptr_t usr_ptr, size_t size, bool zero_new_mem) {
    if (usr_ptr == NULL) {
        if (zero_new_mem) {
            return __os_alloc0(size);
        } else {
            return __os_malloc(size);
        }
    } else {
#if TRACK_ALLOCS
        // alloc data is stored before the ptr
        mem_alloc_t *old_alloc = ALLOC_PTR(usr_ptr);
        if (old_alloc->ptr != usr_ptr) {
            __mem_error(CODE_ALLOC_FAIL, "__do_realloc: alloc %p, size=%i, time=%lu: ptr does not match usr_ptr: %p", 
                old_alloc->ptr, old_alloc->size, old_alloc->time, usr_ptr);
            return NULL;
        }
        // we free the old alloc in this call to __realloc, so we need to ensure that
        // we don't try to free it again in __replace_alloc
        // mem_alloc_t *new_alloc = __realloc(usr_ptr, size, zero_new_mem, true); 
        mem_alloc_t *new_alloc = realloc(old_alloc, size + sizeof(mem_alloc_t)); 

        if (new_alloc != NULL) {
            // we don't pass zero_new_mem here because we already zeroed the new memory in __realloc
            // __replace_alloc(allocator, old_alloc, new_alloc, size, false);
            __replace_alloc(allocator, old_alloc, new_alloc, size, zero_new_mem);
            return new_alloc->ptr;
        } else {
            __mem_error(CODE_ALLOC_FAIL, "failed to reallocate %p to %i bytes", usr_ptr, size);
            return NULL;
        }
#else
        return realloc(usr_ptr, size);
#endif
    }
}

static usr_ptr_t __os_realloc0(usr_ptr_t usr_ptr, size_t new_size) {
    return __do_realloc(&alloc_os, usr_ptr, new_size, true);
}

static usr_ptr_t __os_realloc(usr_ptr_t usr_ptr, size_t size) {
    return __do_realloc(&alloc_os, usr_ptr, size, false);
}

static bool __os_try_realloc(usr_ptr_t usr_ptr, size_t size, bool zero_new_mem, ptr_t *reallocd_mem) {
    void *result = __do_realloc(&alloc_os, usr_ptr, size, zero_new_mem);
    if (result != NULL) {
        if (reallocd_mem != NULL) {
            *reallocd_mem = result;
        }
        return true;
    }
    return false;
}



#define __mem_bounds_is_ram(_ptr) (_ptr != NULL && (size_t)self->start >= BOARD_RAM_START && (size_t)self->end < BOARD_RAM_END)
#define __ptr_is_ram(_ptr) (_ptr != NULL && (size_t)ptr >= BOARD_RAM_START && (size_t)ptr < BOARD_RAM_END)


#if VALIDATE_MEM_BOUNDS
// verifies that the specified memory bounds are fully contained within a valid allocation
static code_t __verify_mem_bounds_valid(mem_bounds_t *bounds, mem_alloc_t **out_alloc) {
    // check if the bounds are within RAM at all
    if ((uint32_t)bounds->start < BOARD_RAM_START || (uint32_t)bounds->start > BOARD_RAM_END ||
        (uint32_t)bounds->end < BOARD_RAM_START || (uint32_t)bounds->end > BOARD_RAM_END ||
        (uint32_t)bounds->end < (uint32_t)bounds->start) {
        // not in RAM, can't be valid
        return CODE_INVALID_DATA;
    }

    // check if the bounds are in static memory
    uint32_t static_ram_start = (uint32_t)BOARD_RAM_START;
    uint32_t static_ram_end = (uint32_t)BOARD_RAM_START + __STATIC_MEM_ALLOCD;

    if (static_ram_start >= static_ram_end) {
        __mem_error(CODE_INVALID_STATE, "static ram start %p is greater than or equal to end %p. if __STATIC_MEM_ALLOCD changed it may require a re-compilation.", static_ram_start, static_ram_end);
    }

    if ((uint32_t)bounds->start > static_ram_start && (uint32_t)bounds->start < static_ram_end) {
        if ((uint32_t)bounds->end < static_ram_end) {
            // static memory, can't be a valid alloc and should be writable
            return CODE_SUCCESS;
        } else {
            // starts in static memory, but ends in heap
            return CODE_OUT_OF_BOUNDS;
        }
    }
    // TODO: per-cpu stack check for multi-core... also multicore stacks can be joined when one core isn't
    // in use (for example on the rp2040/rp2350) so that should be accounted for in the HAL
    if ((uint32_t)bounds->start >= BOARD_STACK_START) {
        if ((uint32_t)bounds->end <= BOARD_STACK_END) {
            // stack memory, should verify that the stack belongs to us and the region is valid
            // (e.g. can not write to the stack of another core, or write to memory below our frame, etc.)
            return CODE_SUCCESS;
        } else {
            // starts in stack, but ends outside of it
            return CODE_OUT_OF_BOUNDS;
        }
    }
    
#if TRACK_ALLOCS
    // if we get here, we are now looking in heap memory to ensure that the bounds fall within a valid alloc
    iterator_t it;
    if_not_try(hashtable_get_iterator(&__allocs, &it, ITERATOR_TARGET_ITEM_VALUE, ITERATOR_TARGET_CONTAINER_ITEM, ITERATOR_DIR_FORWARD)) {
        return false;
    }
    
    while (iterator_next(&it)) {
        mem_alloc_t *alloc = (mem_alloc_t *)it.current;
        if (alloc->ptr == NULL) {
            error(CODE_NULL_REF, "!! alloc %p has a NULL usr_ptr... correcting ptr but this may be a sign of instability", alloc);
            alloc->ptr = USR_PTR(alloc);
        }
        if (bounds->start >= (ptr_t)alloc && bounds->start < (alloc->ptr + alloc->size)) {
            if (bounds->end > alloc->ptr + alloc->size) {
                return CODE_OUT_OF_BOUNDS;
            } else {
                if (out_alloc != NULL) {
                    *out_alloc = alloc;
                }
                return CODE_SUCCESS;
            }
        }
    }
#else
// if we're not tracking allocs, all we can do is verify that the bounds are valid and within the heap
    if ((size_t)bounds->start >= __BOARD_HEAP_START && (size_t)bounds->end < __BOARD_HEAP_END) {
        return CODE_SUCCESS;
    }
#endif

    return CODE_NOT_FOUND;
}
#endif

size_t mem_bounds_get_len(mem_bounds_t *self) {
    if (self == NULL) {
        return 0;
    }
    return self->end - self->start;
}

mem_loc_t mem_bounds_get_loc(mem_bounds_t *self) {
    mem_loc_t loc = MEM_LOC_NONE;
    
    if (self == NULL) {
        return loc;
    }

    if ((size_t)self->start >= BOARD_ROM_START && (size_t)self->end < BOARD_ROM_END) {
        loc |= MEM_LOC_ROM;
    } else if ((size_t)self->start >= BOARD_RAM_START && (size_t)self->end < BOARD_RAM_END) {
        loc |= MEM_LOC_RAM;

        if ((size_t)self->start >= BOARD_STACK_START && (size_t)self->end < BOARD_STACK_END) {
            loc |= MEM_LOC_STACK;
        } else if ((size_t)self->start >= BOARD_STACK_START && (size_t)self->end < BOARD_STACK_END) {
            loc |= MEM_LOC_STACK;
        } else if ((size_t)self->end < __STATIC_MEM_ALLOCD) {
            loc |= MEM_LOC_STATIC;
        } else if ((size_t)self->end < (BOARD_RAM_START + BOARD_RAM_SIZE)) {
            loc |= MEM_LOC_HEAP;
        } else {
            // TODO: somewhere else in ram? shouldn't reach here?
        }
    } else if ((size_t)self->start >= BOARD_FLASH_START && (size_t)self->end < BOARD_FLASH_END) {
        loc |= MEM_LOC_FLASH;
    }

    return loc;
}

mem_type_t mem_bounds_get_type(mem_bounds_t *self) {
    mem_loc_t loc = mem_bounds_get_loc(self);
    if (has_flags(loc, MEM_LOC_ROM)) {
        return MEM_TYPE_EEPROM;
    } else if (has_flags(loc, MEM_LOC_FLASH)) {
        return MEM_TYPE_FLASH;
    } else if (__mem_bounds_is_ram(self)) {
        return MEM_TYPE_SRAM;
    } else {
        return MEM_TYPE_NONE;
    }
}

code_t mem_bounds_verify(mem_bounds_t *self, mem_loc_t valid_locs) {
    mem_loc_t loc = ptr_get_loc(self->start);
    
    if (has_flags(loc, MEM_LOC_ROM)) {
        return (size_t)self->end < BOARD_ROM_END ? CODE_SUCCESS : CODE_OUT_OF_BOUNDS;
    } else if (has_flags(loc, MEM_LOC_FLASH)) {
        return (size_t)self->end < BOARD_FLASH_END ? CODE_SUCCESS : CODE_OUT_OF_BOUNDS;
    } else if (has_flags(loc, MEM_LOC_RAM)) {
        return (size_t)self->end < BOARD_RAM_END ? CODE_SUCCESS : CODE_OUT_OF_BOUNDS;
    } else if (has_flags(loc, MEM_LOC_STACK)) {
        return (size_t)self->end < BOARD_STACK_END ? CODE_SUCCESS : CODE_OUT_OF_BOUNDS;
    } else if (has_flags(loc, MEM_LOC_STATIC)) {
        return (size_t)self->end < __STATIC_MEM_ALLOCD ? CODE_SUCCESS : CODE_OUT_OF_BOUNDS;
    } else if (has_flags(loc, MEM_LOC_HEAP)) {
        return (size_t)self->end < (BOARD_RAM_START + BOARD_RAM_SIZE) ? CODE_SUCCESS : CODE_OUT_OF_BOUNDS;
    } else {
        return CODE_NOT_FOUND;
    }
}

mem_loc_t ptr_get_loc(ptr_t ptr) {
    mem_loc_t loc = MEM_LOC_NONE;
    
    if (ptr == NULL) {
        return loc;
    }

    if ((size_t)ptr >= BOARD_ROM_START && (size_t)ptr < BOARD_ROM_END) {
        loc |= MEM_LOC_ROM;
    } else if ((size_t)ptr >= BOARD_RAM_START && (size_t)ptr < BOARD_RAM_END) {
        loc |= MEM_LOC_RAM;

        if ((size_t)ptr >= BOARD_STACK_START && (size_t)ptr < BOARD_STACK_END) {
            loc |= MEM_LOC_STACK;
        } else if ((size_t)ptr >= BOARD_STACK_START && (size_t)ptr < BOARD_STACK_END) {
            loc |= MEM_LOC_STACK;
        } else if ((size_t)ptr < __STATIC_MEM_ALLOCD) {
            loc |= MEM_LOC_STATIC;
        } else if ((size_t)ptr < (BOARD_RAM_START + BOARD_RAM_SIZE)) {
            loc |= MEM_LOC_HEAP;
        } else {
            // TODO: somewhere else in ram? shouldn't reach here?
        }
    } else if ((size_t)ptr >= BOARD_FLASH_START && (size_t)ptr < BOARD_FLASH_END) {
        loc |= MEM_LOC_FLASH;
    }

    return loc;
}

mem_type_t ptr_get_type(ptr_t ptr) {
    mem_loc_t loc = ptr_get_loc(ptr);

    if (has_flags(loc, MEM_LOC_ROM)) {
        return MEM_TYPE_EEPROM;
    } else if (has_flags(loc, MEM_LOC_FLASH)) {
        return MEM_TYPE_FLASH;
    } else if (__ptr_is_ram(ptr)) {
        return MEM_TYPE_SRAM;
    } else {
        return MEM_TYPE_NONE;
    }
}

code_t ptr_verify(ptr_t ptr, mem_loc_t valid_locs, mem_alloc_t **out_alloc) {
    if (ptr == NULL) {
        return CODE_NULL_REF;
    }
    mem_loc_t loc = ptr_get_loc(ptr);
    return has_any_flags(loc, valid_locs) ? CODE_SUCCESS : CODE_NOT_FOUND;
}

bool is_ptr_valid(ptr_t ptr) {
    return ptr_verify(ptr, MEM_LOC_RAM, NULL) == CODE_SUCCESS;
}



//======== MEMCCPY ========//
static void *__os_memccpy(void *dest, const void *src, int terminator, size_t max_len) {
    // TODO: determine if dest addr is heap or stack, don't verify if it's stack
    mem_alloc_t *alloc = NULL;
#if VALIDATE_MEM_BOUNDS
    code_t result = __verify_mem_bounds_valid(&MEM_REGION(dest, max_len), &alloc);
    if (result == CODE_SUCCESS) {
        return memccpy(dest, src, terminator, max_len);
    } else if (result == CODE_OUT_OF_BOUNDS) {
        __mem_error(CODE_OUT_OF_BOUNDS, "__os_memccpy: dest mem range %p - %p starts within alloc %p - %p, but ends out of bounds", dest, dest + max_len, alloc->ptr, alloc->ptr + alloc->size);
    } else if (result == CODE_NOT_FOUND) {
        __mem_error(CODE_NOT_FOUND, "__os_memccpy: dest mem range %p - %p not found in allocs", dest, dest + max_len);
    } else {
        __mem_error(CODE_INVALID_DATA, "__os_memccpy: unexpected error %i", result);
    }
    return NULL;
#else
    return memccpy(dest, src, terminator, max_len);
#endif
}

static void *__std_ccpy(void *dest, const void *src, int terminator, size_t len) {
    return memccpy(dest, src, terminator, len);
}




//======== MEMCPY ========//
static void *__os_memcpy(usr_ptr_t dst, const void *src, size_t len) {
    // TODO: anything to do here for tracking?
    // what if we are overwriting an existing mem_alloc?
#if VALIDATE_MEM_BOUNDS
    mem_alloc_t *alloc = NULL;
    code_t result = __verify_mem_bounds_valid(&MEM_REGION(dst, len), &alloc);
    if (FAILURE) {
        __mem_error(result, "__os_memcpy: dest mem range %p - %p is not writable", dst, dst + len);
        return NULL;
    }
#endif
    return memcpy(dst, src, len);
}

static void *__os_memset(usr_ptr_t dst, int value, size_t len) {
    // TODO: anything to do here for tracking?
    // what if we are overwriting an existing mem_alloc?
#if VALIDATE_MEM_BOUNDS
    mem_alloc_t *alloc = NULL;
    code_t result = __verify_mem_bounds_valid(&MEM_REGION(dst, len), &alloc);
    if (FAILURE) {
        __mem_error(result, "__os_memset: dest mem range %p - %p is not writable", dst, dst + len);
        return NULL;
    }
#endif
    return memset(dst, value, len);
}

static void *__os_memmove(usr_ptr_t dst, const void *src, size_t len) {
    // TODO: anything to do here for tracking?
    // what if we are overwriting an existing mem_alloc?
#if VALIDATE_MEM_BOUNDS
    mem_alloc_t *alloc = NULL;
    code_t result = __verify_mem_bounds_valid(&MEM_REGION(src, len), &alloc);
    if (FAILURE) {
        __mem_error(result, "__os_memmove: src mem range %p - %p is not valid", src, src + len);
        return NULL;
    }
    result = __verify_mem_bounds_valid(&MEM_REGION(dst, len), &alloc);
    if (FAILURE) {
        __mem_error(result, "__os_memmove: dest mem range %p - %p is not valid", dst, dst + len);
        return NULL;
    }
#endif
    return memmove(dst, src, len);
}





//======== STRDUP ========//
static char *__os_strdup(const char *src) {
    if (src == NULL) {
        return NULL;
    }
    size_t len = strlen(src);
    if (len == 0 || src[0] == '\0') {
        return NULL;
    }
    char *result = __os_malloc(len + 1);
    __os_memcpy(result, src, len);
    result[len] = '\0';
    return result;
}

static char *__os_strndup(const char *src, size_t size) {
    if (src == NULL) {
        return NULL;
    }
    size_t len = strnlen(src, size);
    if (len == 0 || src[0] == '\0') {
        return NULL;
    }
    char *result = __os_malloc(len + 1);
    __os_memcpy(result, src, len);
    result[len] = '\0';
    return result;
}






//======== OWNERS ========//
void mem_set_owner_provider(mem_owner_provider_t provider) {
    __owner_provider = provider;
}

void *mem_alloc_owned(void *owner, size_t size) {
    void *ptr = alloc_os.alloc0(size);
#if TRACK_ALLOCS
    if (ptr != NULL) {
        mem_alloc_t *alloc = ALLOC_PTR(ptr);
        alloc->owner = owner;
        alloc->flags |= MEM_ALLOC_FLAG_OWNED;
    }
#endif
    return ptr;
}

void mem_owner_stats(void *owner, mem_owner_stats_t *out_stats) {
    if (out_stats == NULL) {
        return;
    }
    out_stats->count = 0;
    out_stats->bytes = 0;
    out_stats->owned_count = 0;
    out_stats->owned_bytes = 0;
#if TRACK_ALLOCS
    if (!MEM_INITIALIZED) {
        return;
    }
    iterator_t itr;
    if (IS_FAILURE(hashtable_get_iterator(&__allocs, &itr, ITERATOR_TARGET_ITEM_VALUE, ITERATOR_TARGET_CONTAINER_ITEM, ITERATOR_DIR_FORWARD))) {
        return;
    }
    while (iterator_next(&itr)) {
        mem_alloc_t *alloc = itr.current;
        if (alloc == NULL || alloc->owner != owner) {
            continue;
        }
        out_stats->count++;
        out_stats->bytes += alloc->size;
        if (alloc->flags & MEM_ALLOC_FLAG_OWNED) {
            out_stats->owned_count++;
            out_stats->owned_bytes += alloc->size;
        }
    }
#endif
}

#if TRACK_ALLOCS
// collects up to @max allocations of @owner. the table can't be changed while it is
// walked, so they are gathered first and dealt with after.
static len_t __collect_owned(void *owner, bool owned_only, mem_alloc_t **out, len_t max) {
    len_t n = 0;
    iterator_t itr;
    if (IS_FAILURE(hashtable_get_iterator(&__allocs, &itr, ITERATOR_TARGET_ITEM_VALUE, ITERATOR_TARGET_CONTAINER_ITEM, ITERATOR_DIR_FORWARD))) {
        return 0;
    }
    while (n < max && iterator_next(&itr)) {
        mem_alloc_t *alloc = itr.current;
        if (alloc == NULL || alloc->owner != owner) {
            continue;
        }
        if (owned_only && !(alloc->flags & MEM_ALLOC_FLAG_OWNED)) {
            continue;
        }
        out[n++] = alloc;
    }
    return n;
}
#endif

len_t mem_free_owned(void *owner) {
    len_t freed = 0;
#if TRACK_ALLOCS
    if (owner == NULL || !MEM_INITIALIZED) {
        return 0;
    }
    mem_alloc_t *batch[16];
    len_t n;
    while ((n = __collect_owned(owner, true, batch, 16)) > 0) {
        for (len_t i = 0; i < n; i++) {
            alloc_os.free(batch[i]->ptr);
            freed++;
        }
    }
#endif
    return freed;
}

len_t mem_disown(void *owner) {
    len_t count = 0;
#if TRACK_ALLOCS
    if (owner == NULL || !MEM_INITIALIZED) {
        return 0;
    }
    mem_alloc_t *batch[16];
    len_t n;
    while ((n = __collect_owned(owner, false, batch, 16)) > 0) {
        for (len_t i = 0; i < n; i++) {
            batch[i]->owner = NULL;
            batch[i]->flags &= ~MEM_ALLOC_FLAG_OWNED;
            count++;
        }
    }
#endif
    return count;
}

void mem_usage(len_t *out_count, size_t *out_bytes) {
    alloc_stats_t *stats = __unlock_stats(&alloc_os);
    if (out_count != NULL) {
        *out_count = stats->total.alloc_count - stats->total.free_count;
    }
    if (out_bytes != NULL) {
        *out_bytes = stats->total.allocd - stats->total.freed;
    }
}



//======== STATISTICS ========//
void allocator_update_frame(const allocator_t *allocator, frame_t frame) {
#if TRACK_ALLOCS
#if CFG_USR_PRINT_FRAME_ALLOCS
    alloc_stats_t *stats = __unlock_stats(allocator);
    if (allocator->stats->last_frame.available > 0) {
        size_t available = __alloc_stats_available(stats);
        int diff = allocator->stats->last_frame.available - available;

        if (diff > 0) {
            // allocd
            info("frame[%llu]: %d bytes ALLOCD, %u bytes available", frame, diff, available);
        } else if (diff < 0) {
            // freed
            info("frame[%llu]: %d bytes FREED, %u bytes available", frame, diff, available);
        }
    }

    __alloc_stats_update_frame(stats);
#endif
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



//======== ALLOCATORS ========//
const allocator_t alloc_std = {
    .stats = &__std_stats,
    .alloc = malloc,
    .alloc0 = __std_alloc0,
    .free = free,
    .try_free = __os_try_free,
    .realloc = __std_realloc,
    // TODO: realloc0 - since we don't know the size of the previous allocation, we can't really safely
    // zero-out the new memory because we don't know where it starts.
    // is there any way to ask the standard malloc for the size of an alloc?
    .realloc0 = NULL,
    .try_realloc = __std_try_realloc,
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
    .alloc = __os_malloc,
    .alloc0 = __os_alloc0,
    .free = __os_free,
    .try_free = __os_try_free,
    .realloc = __os_realloc,
    .realloc0 = __os_realloc0,
    .try_realloc = __os_try_realloc,
    .calloc = __os_calloc,
    .strdup = __os_strdup,
    .strndup = __os_strndup,
    .cpy = __os_memcpy,
    .ccpy = __os_memccpy,
    .set = __os_memset,
    .move = __os_memmove,
};

// TODO: should just be a copy of alloc_os...
// allocator_t *mem = (allocator_t*)&alloc_os;
const allocator_t *mem = NULL;

void mem_set_def_allocator(const allocator_t *allocator) {
    mem = allocator;
}

bool mem_is_initialized() {
    return MEM_INITIALIZED;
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

// TODO: track stats per cpu core?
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
static void __init_mem(void *args) {
    if (__mem_init_status != INITIALIZATION_STATUS_UNINITIALIZED) return;
    __mem_init_status = INITIALIZATION_STATUS_INITIALIZING;

    mem_set_def_allocator(&alloc_std);

    if (__STATIC_MEM_ALLOCD == 0 || __STATIC_FLASH_ALLOCD == 0) {
#warning "__STATIC_MEM_ALLOCD or __STATIC_FLASH_ALLOCD is 0, build may require re-compilation. mem location and type checking will not function properly."
        // fatal(CODE_INVALID_STATE, "!! static memory not calculated, build may require re-compilation");
        // carry on: the sizes are only needed to tell where a pointer lives and how much
        // is free. returning here left the status at INITIALIZING for good, so memory
        // never counted as initialized and alloc_os could not be used.
    }

#if TRACK_ALLOCS
    if (hashtable_is_initialized(&__allocs)) {
        fatal(CODE_INVALID_STATE, "allocators already initialized");
    }
#endif

    // log_config_t log_config = LOG_CONFIG();
    // log_config.threshold = LOG_VERBOSE;
    // component_log_init(&__log, &mem, "mem", &log_config);
    
        // use std alloc functions since os_alloc functions rely on this hashtable


#if TRACK_ALLOCS
    hashtable_config_t config = HASHTABLE_CONFIG(
        debug_name_init("mem_allocs")
        .key_type = HASHTABLE_KEY_PTR        
    );
    config.mem = (allocator_t*)&alloc_std;
#if OS_CAPS(CORE_ATOMIC)
    config.lock.scope = LOCK_SCOPE_GLOBAL;
    config.lock.type = LOCK_TYPE_MUTEX;
#endif

    hashtable_init(&__allocs, &config);
#endif
    __alloc_stats_init(__unlock_stats(&alloc_os));
    __alloc_stats_init(__unlock_stats(&alloc_std));

    __mem_init_status = INITIALIZATION_STATUS_INITIALIZED;

#if TRACK_ALLOCS
    // from here on everything that does not name an allocator is tracked
    mem_set_def_allocator(&alloc_os);
#endif
}

void init_mem() {
    __init_mem(NULL);
}

// STARTUP_TASK(__init_mem, PRIORITY_MAX, NULL);