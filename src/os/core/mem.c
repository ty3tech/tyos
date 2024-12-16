#include "t3/mem.h"
#include "t3/core/mem.h"
#include "t3/core/log.h"
#include "t3/core/containers/hashtable.h"
#include "t3/containers/array.h"
#include <stdarg.h>


#define __STATIC_MEM_ALLOCD 16300

#define __INIT_FREE (CFG_SYS_MEM_TOTAL - __STATIC_MEM_ALLOCD)


const allocator_t alloc_os;
const allocator_t alloc_std;
// TODO: keep stats per allocator? or global stats?
static alloc_stats_t *stats = (alloc_stats_t *)&alloc_os.stats;



void alloc_stats_init(alloc_stats_t *self) {
    self->total.alloc_count = 0;
    self->total.free_count = 0;
    self->total.allocd = 0;
    self->total.freed = 0;
    self->total.available = __INIT_FREE;

    self->frame.alloc_count = 0;
    self->frame.free_count = 0;
    self->frame.allocd = 0;
    self->frame.freed = 0;
    self->frame.available = __INIT_FREE;

    self->last_frame.alloc_count = 0;
    self->last_frame.free_count = 0;
    self->last_frame.allocd = 0;
    self->last_frame.freed = 0;
    self->last_frame.available = __INIT_FREE;
}

void alloc_stats_update_frame(alloc_stats_t *self) {
    self->last_frame.alloc_count = self->frame.alloc_count;
    self->last_frame.free_count = self->frame.free_count;
    self->last_frame.allocd = self->frame.allocd;
    self->last_frame.freed = self->frame.freed;
    self->last_frame.available = self->frame.available;

    self->frame.alloc_count = 0;
    self->frame.free_count = 0;
    self->frame.allocd = 0;
    self->frame.freed = 0;
    self->frame.available = self->total.available;
}

void alloc_stats_add(alloc_stats_t *self, len_t allocd, len_t freed) {
    self->total.alloc_count += (allocd > 0);
    self->total.allocd += allocd;
    self->total.available -= allocd;
    self->total.free_count += (freed > 0);
    self->total.freed += freed;
    self->total.available += freed;

    self->frame.alloc_count += (allocd > 0);
    self->frame.allocd += allocd;
    self->frame.available -= allocd;
    self->frame.free_count += (freed > 0);
    self->frame.freed += freed;
    self->frame.available += freed;
}

len_t alloc_stats_available(alloc_stats_t *self) {
    return __INIT_FREE - (self->total.allocd - self->total.freed);
}


// TODO: is it necessary to store these in a hash? 
// or can we simply look for the mem_alloc based of the ptr
// and know whether it's valid or not? i.e. if the mem_alloc has the ptr it's valid
static hashtable_t __allocs = {0};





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

void __print_allocs_summary() {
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

static void __print_allocs() {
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
    __print_allocs_summary();
    __print_allocs();
    // TODO: LOG_FATAL should result in panic in hal layer
#if OS_CAPS(CORE_LOG)
    log_write(NULL, NULL, LOG_FATAL, code, msg, args);
#endif
    hal_panic(msg, args);
#endif
}






//======== ALLOC ========//
#if TRACK_LARGEST_ALLOC
static mem_alloc_t *__find_largest_alloc() {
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

static void *__std_alloc0(len_t size) {
    void *result = malloc(size);
    if (result != NULL) {
        memset(result, 0, size);
    }
    return result;
}

static void __track_alloc(void *alloc_ptr, len_t size) {
    __initialize__(mem);

    alloc_stats_add(stats, size, 0);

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
        if (stats->largest_alloc == NULL || alloc->size > stats->largest_alloc->size) {
            stats->largest_alloc = alloc;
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
        hal_panic("failed to insert allocation %p into hashtable", alloc_ptr);
    }
}

void *talloc(len_t size) {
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
        __track_alloc(alloc_ptr, size);
#endif
    } else {
        __mem_error(CODE_ALLOC_FAIL, "failed to allocate %i bytes", size);
        hal_panic("failed to allocate %i bytes", size);
    }

#if TRACK_ALLOCS
    // alloc data is stored before the ptr
    return alloc_ptr + sizeof(mem_alloc_t);
#else
    return alloc_ptr;
#endif
}

void *tcalloc(len_t count, len_t size) {
    return talloc(size *  count);
}

static void *__os_alloc0(len_t size) {
    void *result = talloc(size);
    if (result != NULL) {
        memset(result, 0, size);
    }
    return result;
}

#if TRACK_ALLOCS
array_t *mem_get_allocs() {
    array_create_args_t args = ARRAY_CREATE_ARGS_DEF();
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
    arraylist_create_args_t args = ARRAYLIST_CREATE_ARGS_DEF();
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
static bool __free_alloc(void *alloc_ptr, bool force) {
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

        alloc_stats_add(stats, 0, alloc->size);

        if_try(hashtable_remove(&__allocs, alloc_ptr)) {
#if TRACK_LARGEST_ALLOC
            if (stats->largest_alloc != NULL && stats->largest_alloc->ptr == alloc_ptr) {
                stats->largest_alloc = NULL;

                // find next largest alloc?
                __find_largest_alloc();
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
            __free_alloc(alloc_ptr, false);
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
        return __free_alloc(alloc_ptr, false);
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
        __free_alloc(alloc_ptr, true);
#else
        free(usr_ptr);
#endif
    } else {
        // TODO: panic here?
        error(CODE_NULL_REF, "attempted to free null pointer");
    }
}





//======== REALLOC ========//
static void *__std_realloc(void *ptr, len_t size) {
    if (ptr == NULL) {
        return malloc(size);
    } else {
        return realloc(ptr, size);
    }
}

static void __replace_alloc(void *alloc_ptr, void *new_alloc, len_t new_size, bool zero_new_mem) {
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

        len_t diff = new_size - alloc->size;
        ticks_t new_time = get_ticks();
        alloc_stats_add(stats, diff, 0);

        if (alloc_ptr == new_alloc) {
            // addr stayed the same, update existing alloc
#if MEMLOG_VERBOSE
            info("mem >> realloc update %p, from_size=%i, to_size=%i, time=%lu, elapsed=%lu, total=%d", 
                usr_ptr, alloc->size, new_size, new_time, new_time - alloc->time, (__alloc_total - __free_total));
#endif

            if (zero_new_mem) {
                len_t diff = new_size - alloc->size;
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
            if_not_try(hashtable_remove(&__allocs, alloc_ptr)) {
                fatal(CODE_FREE_FAIL, "failed to remove allocation %p from hashtable", alloc_ptr);
            }

            // re-use same alloc because it should now be located at the beginning of
            // the new memory block, just update and re-insert it into table
            if (zero_new_mem) {
                len_t diff = new_size - alloc->size;
                if (diff > 0) {
                    memset(new_alloc + alloc->size, 0, diff);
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
                if (stats->largest_alloc == NULL || alloc->size > stats->largest_alloc->size) {
                    stats->largest_alloc = alloc;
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

void *__os_realloc(void *usr_ptr, len_t size, bool zero_new_mem) {
    if (usr_ptr == NULL) {
        return talloc(size);
    } else {
#if TRACK_ALLOCS
        // alloc data is stored before the ptr
        void *alloc_ptr = usr_ptr - sizeof(mem_alloc_t);
        void *new_alloc = realloc(alloc_ptr, size + sizeof(mem_alloc_t));
        alloc_ptr = usr_ptr - sizeof(mem_alloc_t);

        if (new_alloc != NULL) {
            __replace_alloc(alloc_ptr, new_alloc, size, zero_new_mem);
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

static void *__os_realloc0(void *ptr, len_t new_size) {
    return __os_realloc(ptr, new_size, true);
}

void *trealloc(void *obj, len_t size) {
    return __os_realloc(obj, size, false);
}

bool try_realloc(void **obj, len_t size) {
    void *result = trealloc(*obj, size);
    if (result != NULL) {
        *obj = result;
        return true;
    }
    return false;
}





//======== STRDUP ========//
static char *tstrdup(const char *src) {
    if (src == NULL) {
        return NULL;
    }
    len_t len = strlen(src);
    if (len == 0 || src[0] == '\0') {
        return NULL;
    }
    char *result = talloc(len + 1);
    memcpy(result, src, len);
    result[len] = '\0';
    return result;
}

static char *tstrndup(const char *src, len_t size) {
    if (src == NULL) {
        return NULL;
    }
    len_t len = strnlen(src, size);
    if (len == 0 || src[0] == '\0') {
        return NULL;
    }
    char *result = talloc(len + 1);
    memcpy(result, src, len);
    result[len] = '\0';
    return result;
}






//======== STATISTICS ========//
void mem_update_frame(frame_t frame) {
#if CFG_USR_PRINT_FRAME_ALLOCS

    if (stats->last_frame.available > 0) {
        len_t available = alloc_stats_available(stats);
        int diff = stats->last_frame.available - available;

        if (diff > 0) {
            // allocd
            info("frame[%u]: %i bytes ALLOCD, %i bytes available", frame, diff, available);
        } else if (diff < 0) {
            // freed
            info("frame[%u]: %i bytes FREED, %i bytes available", frame, diff, available);
        }
    }

    alloc_stats_update_frame(stats);
#endif
}

len_t mem_available() {
    return alloc_stats_available((alloc_stats_t*)&mem->stats);
}





//======== COPY ========//
static void *__os_memcpy(void *dst, const void *src, len_t len) {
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
    .alloc = malloc,
    .alloc0 = __std_alloc0,
    .free = free,
    .try_free = try_free,
    .realloc = __std_realloc,
    .calloc = calloc,
    .strdup = strdup,
    .strndup = strndup,
    .cpy = memcpy,
    .set = memset,
    .move = memmove,
};

const allocator_t alloc_os = {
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



//======== INITIALIZER ========//
__initializer__(mem,
    if (hashtable_is_initialized(&__allocs)) {
        fatal(CODE_INVALID_STATE, "allocators already initialized");
    }

    // log_config_t log_config = LOG_CONFIG_CREATE_ARGS_DEF();
    // log_config.threshold = LOG_VERBOSE;
    // component_log_init(&__log, &mem, "mem", &log_config);
    
    hashtable_config_t config = HASHTABLE_CONFIG_DEF();
    debug_name_set(&config, "mem_allocs");
    config.key_type = HASHTABLE_KEY_PTR;
    // use std alloc functions since os_alloc functions rely on this hashtable
    config.mem = (allocator_t*)&alloc_std;
    hashtable_init(&__allocs, &config);
    alloc_stats_init(stats);
    alloc_stats_init(stats);
    debug("mem initialized, using default allocator: alloc_os");
    mem_set_def_allocator(&alloc_os);
)