#include "common.h"
#include "t3/core.h"
#include "t3/time.h"
#include "t3/log.h"
#include "t3/shared/hash.h"
#include <stdarg.h>
#include <string.h>

// TODO: move mem_alloc to shared
#define __KILOBYTE 1024
#define __MEGABYTE (__KILOBYTE * 1000)
#define __GIGABYTE (__MEGABYTE * 1000)

// TODO: platform specific definitions in CMake
#define __TOTAL_RAM (1024 * 256)
#define __SYS_ALLOC (1024 * 10)
#define __TOTAL_FREE (__TOTAL_RAM - __SYS_ALLOC)


#if TRACK_ALLOCS
#define TRACK_ALLOC_BEFORE 1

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


    info("\r\n::FRAME ALLOCATIONS::");
    indent(1);
    // info("frame alloc count: %i, free count: %i, active count: %i", __alloc_count_frame, __free_count_frame, __alloc_count_frame - __free_count_frame);
    // info("frame alloc: %i, frame freed: %i, frame cur: %i", __alloc_frame, __free_frame, __alloc_frame - __free_frame);
        info("frame count: %i allocs", __alloc_count_frame - __free_count_frame);
        info("frame alloc[%i]: %i bytes", __alloc_count_frame, __alloc_frame);
        info("frame freed[%i]: %i bytes", __free_count_frame, __free_frame);
    indent(-1);
    info("::TOTAL ALLOCATIONS::");
    indent(1);
    // info("total alloc count: %i, free count: %i, active count: %i", __alloc_count_total, __free_count_total, __alloc_count_total - __free_count_total);
    // info("total alloc: %i, total freed: %i, total cur: %i", __alloc_total, __free_total, __alloc_total - __free_total);
        info("total count: %i allocs", __alloc_count_total - __free_count_total);
        info("total alloc[%i]: %i bytes", __alloc_count_total, __alloc_total);
        info("total freed[%i]: %i bytes", __free_count_total, __free_total);
    indent(-1);
    if (__largest_alloc != NULL) {
        info("::LARGEST ALLOCATION::");
        indent(1);
        info("ptr: %p, size: %i, time: %lu", __largest_alloc->ptr, __largest_alloc->size, __largest_alloc->time);
        indent(-1);
        info("\r\n");
    }
    indent(-1);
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
        // free(keys);
        indent(-1);
    }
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
        // free(keys);
    }
    return __largest_alloc;
}

__attribute__((constructor))
static void __init_alloc_tracking() {
    hashtable_config_t config = hashtable_config_default();
    config.key_type = HASHTABLE_KEY_POINTER;
    hashtable_init(&__allocs, &config);
}

static void __track_alloc(void *ptr, len_t size) {
    __alloc_count_total++;
    __alloc_count_frame++;
    __alloc_total += size;
    __alloc_frame += size;

    #if TRACK_ALLOC_BEFORE
    mem_alloc_t *alloc = ptr;
    #else
    mem_alloc_t *alloc = ptr + size;
    #endif
    alloc->ptr = ptr;
    alloc->size = size;
    alloc->time = get_ticks();

    if (hashtable_insert(&__allocs, ptr, alloc) == CODE_SUCCESS) {
        if (__largest_alloc == NULL || alloc->size > __largest_alloc->size) {
            __largest_alloc = alloc;
        }
    } else {
        if (hashtable_insert(&__allocs, ptr, alloc) == CODE_SUCCESS) {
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
    void *key = ptr - sizeof(mem_alloc_t);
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
            // remove old alloc, insert new alloc
            try(hashtable_remove(&__allocs, key));
            // free(alloc);

            // re-use same alloc because it should now be located at the beginning of
            // the new memory block, just update and re-insert it into table
            alloc->size = new_size;
            alloc->ptr = new_alloc;
            alloc->time = get_ticks();

            if (hashtable_insert(&__allocs, new_alloc, alloc) == CODE_SUCCESS) {
                if (__largest_alloc == NULL || alloc->size > __largest_alloc->size) {
                    __largest_alloc = alloc;
                }
            } else {
                if (hashtable_insert(&__allocs, new_alloc, alloc) == CODE_SUCCESS) {
                    panic("my bad!");
                }
                panic("failed to insert allocation %p into hashtable", new_alloc);
            }
        }
    } else {
        error(CODE_KEY_NOT_FOUND, "!! failed to find allocation for key %p", ptr);
    }
    
}

static void __free_alloc(void *ptr, bool force) {
    mem_alloc_t *alloc;

    // TODO: should we bother checking hashtable_is_init or assume it is, 
    // meaning talloc has been called at least once by now?
    // if (!hashtable_is_initialized(&__allocs)) {
    //     hashtable_init(&__allocs, sizeof(ptr_t) * 50, sizeof(ptr_t), HASHTABLE_DEF_HASH_FN, hash_key_compare_by_val, HASHTABLE_DEF_FLAGS);
    // }

#if TRACK_ALLOC_BEFORE
    // alloc data is stored before the ptr
    void *key = ptr - sizeof(mem_alloc_t);
#else
    // alloc data is stored after the ptr
    void *key = ptr;
#endif
    if (hashtable_try_get(&__allocs, key, (void**)&alloc) && alloc != NULL) {
        __free_count_total++;
        __free_count_frame++;
        __free_total += alloc->size;
        __free_frame += alloc->size;

        if (hashtable_remove(&__allocs, key) == CODE_SUCCESS) {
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

__attribute__((malloc, malloc(tfree, 1)))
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

// TODO: get rid of size here?
void *tfree(void *obj) {
    if (obj != NULL) {
#if TRACK_ALLOCS
        __free_alloc(obj, true);
#else
        free(obj);
#endif
    } else {
        // TODO: panic here?
        error(CODE_NULL_REF, "attempted to free null pointer");
    }
    return NULL;
}

bool *try_realloc(void **obj, len_t size) {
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

void report_frame_allocs(frame_t frame) {
#if TRACK_ALLOCS
    if (__alloc_frame != __free_frame) {
        // if (__alloc_frame > __free_frame) {
        //     info("<FRAME [%u] ALLOC_SUMMARY> %i bytes allocated", frame, __alloc_frame - __free_frame);
        // } else if (__free_frame > __alloc_frame) {
        //     info("<FRAME [%u] ALLOC_SUMMARY> %i bytes freed", frame, __free_frame - __alloc_frame);
        // }
        // __print_allocs_summary();
    }
    
    __alloc_frame = 0;
    __free_frame = 0;
    __alloc_count_frame = 0;
    __free_count_frame = 0;
#endif
}









__attribute__((weak)) void hal_nop(void) {
    asm volatile("nop");
}

void nop(void) {
    hal_nop();
}


void idgen_init(idgen_t *self, id32_t start_id) {
    // reserve id 0 for null
    if (start_id == 0) {
        warn("id 0 is reserved, starting from 1");
        start_id = 1;
    }
    self->__next_id = start_id;
}

id32_t idgen_next(idgen_t *self) {
    if (self->__next_id == 0) {
        // warn("idgen not initialized, initializing...");
        idgen_init(self, 1);
    }
    // TODO: thread safety, atomic increment
    return self->__next_id++;
}

// string length already-allocated
code_t strla(str_t *self, const char *text, str_len_t len) {
    if (self->was_allocated) {
        str_dispose(self);
    }
    
    if (strempty(text)) {
        if (len > 0) {
            // create empty but allocated string of length len
            self->text = talloc(sizeof(char) * (len + 1));
            memset((void *)self->text, 0, len + 1);
            self->len = len;
            self->null_term = true;
            self->was_allocated = true;
            return CODE_SUCCESS;
        } else {
            // create empty string
            self->text = NULL;
            self->len = len;
            self->null_term = false;
            self->was_allocated = false;
            return CODE_SUCCESS;
        }
    }

    char *null_term = memchr(text, '\0', TEXT_LEN);

    self->text = text;
    self->null_term = (null_term != NULL);
    self->len = len;
    self->was_allocated = false;

    if (null_term != NULL) {
        if ((null_term - text) != len) {
            // string is not null terminated, or is a substring. copy into new buffer
            char *buf = talloc(len + 1);
            strncpy(buf, text, len);
            buf[len] = '\0';
            self->text = buf;
            self->was_allocated = true;
            // warn("string length %i does not match null terminator pos %i", len, null_term - text);
        }
    }

    return CODE_SUCCESS;
}

str_t strl(const char *text, str_len_t len) {
    if (text == NULL) {
        return (str_t){0};
    }

    str_t result = {0};
    code_t code = strla(&result, text, len);
    if (code != CODE_SUCCESS) {
        return (str_t){0};
    } else {
        return result;
    }
}

code_t stra(str_t *self, const char *text) {
    if (self->was_allocated) {
        str_dispose(self);
    }

    if (strempty(text)) {
        self->text = NULL;
        self->len = 0;
        self->null_term = false;
        self->was_allocated = false;
        return CODE_SUCCESS;
    }

    char *null_term = memchr(text, '\0', TEXT_LEN);

    if (null_term == NULL) {
        return error(CODE_PARSE_FAIL, "string not null terminated: %s", str);
    }

    self->text = text;
    self->null_term = true;
    self->len = null_term - text;
    self->was_allocated = false;

    return CODE_SUCCESS;
}

str_t str(const char *text) {
    if (text == NULL) {
        return (str_t){0};
    }

    str_t result = {0};
    code_t code = stra(&result, text);
    if (code != CODE_SUCCESS) {
        return (str_t){0};
    } else {
        return result;
    }

    // char *null_term = memchr(text, '\0', TEXT_LEN);

    // if (null_term == NULL) {
    //     // text_t str;
    //     // memccpy(str, text, '\0', TEXT_LEN);
    //     error(CODE_PARSE_FAIL, "string not null terminated: %s", str);
    //     return (str_t){0};
    // }

    // return (str_t){
    //     .text = text,
    //     .null_term = true,
    //     .len = null_term - text,
    // };
}

bool strempty(const char *str) {
    return str == NULL || str[0] == '\0';
}

len_t strsize(const char *str) {
    if (str == NULL) {
        // null string is serialized as a single \0 byte
        return sizeof(char);
    }

    // strings are serialized with a size byte before them to ensure null termination is not necessary
    len_t len = strnlen(str, 0xfe) + 1;

    return sizeof(char) * len;
}

char *strclone(const char *src) {
    if (src == NULL) {
        return NULL;
    }

    len_t len = strnlen(src, 0xfe) + 1;

    char *dest = talloc(len);
    strncpy(dest, src, len - 1);
    dest[len - 1] = '\0';
    return dest;   
}

void str_dispose(str_t *str) {
    if (str->was_allocated) {
        tfree((void *)str->text);
        str->was_allocated = false;
    }
    stra(str, NULL);
}

bool has_flag(unsigned long flags, unsigned long flag) {
    return (flags & flag) == flag;
}

void set_flag(void *flags, unsigned long flag, bool on) {
    if (on) {
        *(unsigned long*)flags |= flag;
    } else {
        *(unsigned long*)flags &= ~flag;
    }
}

void toggle_flag(void *flags, unsigned long flag) {
    *(unsigned long*)flags ^= flag;
}

unsigned char flag_count(unsigned long flags) {
    unsigned char count = 0;
    for (unsigned char i = 0; i < sizeof(flags * 8); i++) {
        count += (flags & (1 << i));
    }
    return count;
}

