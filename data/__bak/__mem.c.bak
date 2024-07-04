#include "t3/core.h"
#include "t3/log.h"
#include "t3/shared/hash.h"
#include <stdarg.h>


#define __STATIC_MEM_ALLOCD 12000

#define __INIT_FREE (CFG_SYS_MEM_TOTAL - __STATIC_MEM_ALLOCD)


#if TRACK_ALLOCS
#define TRACK_ALLOC_BEFORE 1

static void *__std_realloc(void *ptr, len_t size) {
    if (ptr == NULL) {
        return malloc(size);
    } else {
        return realloc(ptr, size);
    }
}

allocator_t alloc_std = {
    .alloc = malloc,
    .free = free,
    .realloc = __std_realloc,
    .calloc = calloc,
    .strdup = strdup,
};

allocator_t alloc_os = {
    .alloc = talloc,
    .free = tfree,
    .realloc = trealloc,
    .calloc = tcalloc,
    .strdup = tstrdup,
};

allocator_t mem = {
    .alloc = malloc,
    .free = free,
    .realloc = realloc,
    .calloc = calloc,
    .strdup = strdup,
};


typedef struct {
    // TODO: do we need to track ptr? it should be calculable from the ptr to the mem_alloc?
    ticks_t time;
    len_t size;
    void *ptr;
} mem_alloc_t;

static hashtable_t __allocs = {0};

static len_t __alloc_count_total = 0;
static len_t __free_count_total = 0;
static int __alloc_total = 0;
static int __free_total = 0;

static len_t __alloc_count_frame = 0;
static len_t __free_count_frame = 0;
static int __alloc_frame = 0;
static int __free_frame = 0;

mem_alloc_t *__largest_alloc = NULL;
static int __last_frame_available;

void mem_set_def_allocator(allocator_t *allocator) {
    mem = *allocator;
}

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
    info((char*)__alloc_summary_template, 
        __alloc_count_frame, __alloc_frame, 
        __free_count_frame, __free_frame,
        __alloc_count_frame - __free_count_frame, __alloc_frame - __free_frame,
        __alloc_count_total, __alloc_total, 
        __free_count_total, __free_total,
        __alloc_count_total - __free_count_total, __alloc_total - __free_total, 
        __largest_alloc->ptr, __largest_alloc->size, __largest_alloc->time);


    // info("\r\n::FRAME ALLOCATIONS::");
    // indent(1);
    // // info("frame alloc count: %i, free count: %i, active count: %i", __alloc_count_frame, __free_count_frame, __alloc_count_frame - __free_count_frame);
    // // info("frame alloc: %i, frame freed: %i, frame cur: %i", __alloc_frame, __free_frame, __alloc_frame - __free_frame);
    //     info("frame count: %i allocs", __alloc_count_frame - __free_count_frame);
    //     info("frame alloc[%i]: %i bytes", __alloc_count_frame, __alloc_frame);
    //     info("frame freed[%i]: %i bytes", __free_count_frame, __free_frame);
    // indent(-1);
    // info("::TOTAL ALLOCATIONS::");
    // indent(1);
    // // info("total alloc count: %i, free count: %i, active count: %i", __alloc_count_total, __free_count_total, __alloc_count_total - __free_count_total);
    // // info("total alloc: %i, total freed: %i, total cur: %i", __alloc_total, __free_total, __alloc_total - __free_total);
    //     info("total count: %i allocs", __alloc_count_total - __free_count_total);
    //     info("total alloc[%i]: %i bytes", __alloc_count_total, __alloc_total);
    //     info("total freed[%i]: %i bytes", __free_count_total, __free_total);
    // indent(-1);
    // if (__largest_alloc != NULL) {
    //     info("::LARGEST ALLOCATION::");
    //     indent(1);
    //     info("ptr: %p, size: %i, time: %lu", __largest_alloc->ptr, __largest_alloc->size, __largest_alloc->time);
    //     indent(-1);
    //     info("\r\n");
    // }
    // indent(-1);
}

static void __print_allocs() {
    mem_alloc_t *alloc;
    len_t key_count;
    void **keys = hashtable_keys(&__allocs, &key_count);
    
    if (key_count > 0) {
        info("::ALLOCATIONS::");
        indent(1);

        for (int i = 0; i < key_count; i++) {
            void *key = keys[i];
            if (key == NULL) {
                continue;
            }
            if (hashtable_try_get(&__allocs, key, (void**)&alloc) && alloc != NULL) {
                if (alloc->ptr == NULL) {
                    error(CODE_NULL_REF, "!! alloc %p, size=%i, time=%lu does not contain a ptr", key, alloc->size, alloc->time);
                } else if (alloc->ptr != key) {
                    error(CODE_INVALID_DATA, "!! alloc %p, size=%i, time=%lu: ptr does not match key: %p", alloc->ptr, alloc->size, alloc->time, key);
                } else {
                    info(">> alloc %p, size=%i, time=%lu", alloc->ptr, alloc->size, alloc->time);
                }
            } else {
                error(CODE_KEY_NOT_FOUND, "!! failed to find allocation for key %p", key);
            }
        }
        indent(-1);
    }
    free(keys);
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
    log_write(&def_log, LOG_FATAL, code, msg, args);
    panic(msg, args);
#endif
}

static mem_alloc_t *__find_largest_alloc() {
    if (__largest_alloc == NULL) {
        len_t key_count;
        void **keys = hashtable_keys(&__allocs, &key_count);

        for (int i = 0; i < key_count; i++) {
            void *key = keys[i];
            if (key == NULL) {
                continue;
            }
            mem_alloc_t *alloc;
            if (hashtable_try_get(&__allocs, key, (void**)&alloc) && alloc != NULL) {
                if (__largest_alloc == NULL || alloc->size > __largest_alloc->size) {
                    __largest_alloc = alloc;
                }
            } else {
                error(CODE_KEY_NOT_FOUND, "!! failed to find allocation for key %p", key);
            }
        }
        free(keys);
    }
    return __largest_alloc;
}

static void __init_alloc_tracking() {
    hashtable_config_t config = hashtable_config_default();
    config.name = "mem_allocs";
    config.key_type = HASHTABLE_KEY_PTR;
    config.mem = &alloc_std;
    hashtable_init(&__allocs, &config);
}

STARTUP_TASK(__init_alloc_tracking, 1);

static void __track_alloc(void *ptr, len_t size) {
    __init_alloc_tracking();
    
    __alloc_count_total++;
    __alloc_count_frame++;
    __alloc_total += size;
    __alloc_frame += size;

    #if TRACK_ALLOC_BEFORE
    mem_alloc_t *alloc = ptr;
    void *key = ptr + sizeof(mem_alloc_t);
    #else
    mem_alloc_t *alloc = ptr + size;
    void *key = ptr;
    #endif
    alloc->ptr = ptr;
    alloc->size = size;
    alloc->time = get_ticks();

    if (hashtable_insert(&__allocs, key, alloc) == CODE_SUCCESS) {
        if (__largest_alloc == NULL || alloc->size > __largest_alloc->size) {
            __largest_alloc = alloc;
        }
    } else {
        if (hashtable_insert(&__allocs, key, alloc) == CODE_SUCCESS) {
            panic("oops!");
        } 
        panic("failed to insert allocation %p into hashtable", ptr);
    }
}

// TODO: is it necessary to store these in a hash? 
// or can we simply look for the mem_alloc based of the ptr
// and know whether it's valid or not? i.e. if the mem_alloc has the ptr it's valid
static void __replace_alloc(void *ptr, void *new_alloc, len_t new_size) {
    mem_alloc_t *alloc;
#if TRACK_ALLOC_BEFORE
    // alloc data is stored before the ptr
    void *key = ptr + sizeof(mem_alloc_t);
#else
    // alloc data is stored after the ptr
    void *key = ptr;
#endif
    if (hashtable_try_get(&__allocs, key, (void**)&alloc) && alloc != NULL) {
        if (ptr == new_alloc) {
            // addr stayed the same, update existing alloc
            if (alloc->ptr != ptr) {
                error(CODE_NULL_REF, "!! alloc %p, size=%i, time=%lu: ptr does not match key: %p", 
                    alloc->ptr, alloc->size, alloc->time, ptr);
            } else {
                alloc->size = new_size;
                alloc->time = get_ticks();
            }
        } else {
#if TRACK_ALLOC_BEFORE
            // alloc data is stored before the ptr
            void *new_key = new_alloc + sizeof(mem_alloc_t);
#else
            // alloc data is stored after the ptr
            void *new_key = new_alloc;
#endif
            // remove old alloc, insert new alloc
            try(hashtable_remove(&__allocs, key));
            // free(alloc);

            // re-use same alloc because it should now be located at the beginning of
            // the new memory block, just update and re-insert it into table
            alloc->size = new_size;
            alloc->ptr = new_alloc;
            alloc->time = get_ticks();

            if (hashtable_insert(&__allocs, new_key, alloc) == CODE_SUCCESS) {
                if (__largest_alloc == NULL || alloc->size > __largest_alloc->size) {
                    __largest_alloc = alloc;
                }
            } else {
                if (hashtable_insert(&__allocs, new_key, alloc) == CODE_SUCCESS) {
                    panic("my bad!");
                }
                panic("failed to insert allocation %p into hashtable", new_key);
            }
        }
    } else {
        if (!hashtable_try_get(&__allocs, key, (void**)&alloc) && alloc != NULL) {
            fatal(CODE_KEY_NOT_FOUND, "!! failed to find allocation for key %p", ptr);            
        }
    }
    
}

static void __free_alloc(void *ptr, bool force) {
    mem_alloc_t *alloc;

    // TODO: should we bother checking hashtable_is_init or assume it is, 
    // meaning talloc has been called at least once by now?
    // if (!hashtable_is_initialized(&__allocs)) {
    //     hashtable_init(&__allocs, sizeof(ptr_t) * 50, sizeof(ptr_t), HASHTABLE_DEF_HASH_FN, hash_key_compare_by_val, HASHTABLE_DEF_FLAGS);
    // }

    if (hashtable_try_get(&__allocs, ptr, (void**)&alloc) && alloc != NULL) {
        __free_count_total++;
        __free_count_frame++;
        __free_total += alloc->size;
        __free_frame += alloc->size;

        if (hashtable_remove(&__allocs, ptr) == CODE_SUCCESS) {
            if (__largest_alloc != NULL && __largest_alloc->ptr == ptr) {
                __largest_alloc = NULL;

                // find next largest alloc?
                __find_largest_alloc();
            }
        } else {
            if (force) {
                __mem_error(CODE_FREE_FAIL, "failed to remove allocation %p from hashtable", ptr);
                panic("failed to remove allocation %p from hashtable", ptr);
            }
        }

#if TRACK_ALLOC_BEFORE
        // alloc data is stored before the ptr
        free(ptr - sizeof(mem_alloc_t));
#else
        // alloc data is stored after the ptr
        free(ptr);
#endif
    } else {
        if (force) {
            __mem_error(CODE_FREE_FAIL, "failed to find allocation for %p", ptr);
            panic("failed to find allocation for %p", ptr);
        }
    }
}
#endif

// __attribute__((malloc, malloc(tfree, 1)))
__malloc_like __result_use_check __alloc_size(1) _NOTHROW
void *talloc(len_t size) {
    if (size == 0) {
        return NULL;
    }
#if TRACK_ALLOCS
    void *result = malloc(size + sizeof(mem_alloc_t));
#else
    void *result = malloc(size);
#endif

    if (result != NULL) {
#if TRACK_ALLOCS
        __track_alloc(result, size);
#endif
    } else {
        __mem_error(CODE_ALLOC_FAIL, "failed to allocate %i bytes", size);
        panic("failed to allocate %i bytes", size);
    }

    if (result == (void*)0x20012084) {
        debug("allocd 0x20012084");
    }

#if TRACK_ALLOCS
#if TRACK_ALLOC_BEFORE
    return result + sizeof(mem_alloc_t);
#else
    return result;
#endif
#else
    return result;
#endif
}

void *tcalloc(len_t count, len_t size) {
    return talloc(size *  count);
}

void *try_free(void *obj) {
    if (obj != NULL) {
#if TRACK_ALLOCS
        __free_alloc(obj, false);
#else
        free(obj);
#endif
    }
    return NULL;
}

void tfree(void *obj) {
    if (obj != NULL) {
        if (obj == (void*)0x20012084) {
            debug("freeing 0x20012084");
        }
#if TRACK_ALLOCS
        __free_alloc(obj, true);
#else
        free(obj);
#endif
    } else {
        // TODO: panic here?
        error(CODE_NULL_REF, "attempted to free null pointer");
    }
}

bool try_realloc(void **obj, len_t size) {
    void *result = trealloc(*obj, size);
    if (result != NULL) {
        *obj = result;
        return true;
    }
    return false;
}

void *trealloc(void *obj, len_t size) {
    if (obj == NULL) {
        return talloc(size);
    } else {
        // TODO: update mem_alloc size
        void *ptr = obj;
        void *result = realloc(obj, size);

        if (result != NULL) {
            __replace_alloc(ptr, result, size);
            return result;
        } else {
            __mem_error(CODE_ALLOC_FAIL, "failed to reallocate %i bytes", size);
            panic("failed to reallocate %i bytes", size);
        }
    }
}

char *tstrdup(const char *src) {
    if (src == NULL) {
        return NULL;
    }
    char *result = strdup(src);
    __track_alloc(result, strlen(result) + 1);
    return result;

    // len_t len = strlen(src);
    // char *dest = talloc(len + 1);
    // if (dest != NULL) {
    //     strncpy(dest, src, len);
    //     dest[len] = '\0';
    // }
    // return dest;
}

void mem_update_frame(frame_t frame) {
#if CFG_USR_PRINT_FRAME_ALLOCS
    // if (__alloc_frame != __free_frame) {
    //     // if (__alloc_frame > __free_frame) {
    //     //     info("<FRAME [%u] ALLOC_SUMMARY> %i bytes allocated", frame, __alloc_frame - __free_frame);
    //     // } else if (__free_frame > __alloc_frame) {
    //     //     info("<FRAME [%u] ALLOC_SUMMARY> %i bytes freed", frame, __free_frame - __alloc_frame);
    //     // }
    //     // __print_allocs_summary();
    // }

    if (__last_frame_available > 0) {
        int diff = __last_frame_available - mem_available();

        if (diff > 0) {
            // allocd
            info("frame[%u]: %i bytes ALLOCD", frame, diff);
        } else if (diff < 0) {
            // freed
            info("frame[%u]: %i bytes FREED", frame, diff);
        }
    }

    __last_frame_available = mem_available();
    
    __alloc_frame = 0;
    __free_frame = 0;
    __alloc_count_frame = 0;
    __free_count_frame = 0;
#endif
}

len_t mem_available() {
    return __INIT_FREE - (__alloc_total - __free_total);
}