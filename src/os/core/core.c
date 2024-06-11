#include "t3/core.h"
#include "t3/time.h"
#include "t3/log.h"
#include "t3/shared/hash.h"
#include <stdarg.h>
#include <string.h>

#define __KILOBYTE 1024
#define __MEGABYTE (__KILOBYTE * 1000)
#define __GIGABYTE (__MEGABYTE * 1000)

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

static mem_alloc_t *__find_largest_alloc() {
    if (__largest_alloc == NULL) {
        void **keys = hashtable_keys(&__allocs);
        len_t key_count = hashtable_len(&__allocs);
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
    }
    return __largest_alloc;

}

// TODO: create mem_alloc struct to track memory usage in debug
static void __track_alloc(void *ptr, len_t size) {
    __alloc_count_total++;
    __alloc_count_frame++;
    __alloc_total += size;
    __alloc_frame += size;

    if (!hashtable_is_initialized(&__allocs)) {
        hashtable_init(&__allocs, sizeof(ptr_t) * 50, sizeof(ptr_t), HASHTABLE_DEF_HASH_FN, hash_key_compare_by_ref, HASHTABLE_DEF_FLAGS);
    }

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
        panic("failed to insert allocation %p into hashtable", ptr);
    
    }
}

static void __free_alloc(void *ptr) {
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
            panic("failed to remove allocation %p from hashtable", ptr);
        }

#if TRACK_ALLOC_BEFORE
        // alloc data is stored before the ptr
        free(ptr - sizeof(mem_alloc_t));
#else
        // alloc data is stored after the ptr
        free(ptr);
#endif
    } else {
        print_allocs_summary();
        len_t key_count = hashtable_len(&__allocs);

        if (key_count > 0) {
            void **keys = hashtable_keys(&__allocs);
            info("::ALLOCATIONS::");
            indent(1);

            for (int i = 0; i < key_count; i++) {
                void *key = keys[i];
                if (key == NULL) {
                    continue;
                }
                if (hashtable_try_get(&__allocs, key, (void**)&alloc) && alloc != NULL) {
                    if (alloc->ptr == ptr) {
                        error(CODE_NULL_REF, "!! alloc %p, size=%i, time=%lu does not contain a ptr", key, alloc->size, alloc->time);
                    } else {
                        info(">> alloc %p, size=%i, time=%lu", key, alloc->size, alloc->time);
                    }
                } else {
                    error(CODE_KEY_NOT_FOUND, "!! failed to find allocation for key %p", key);
                }
            }

            indent(-1);
        }
        panic("failed to find allocation for %p", ptr);
    }
}
#endif

__attribute__((malloc, malloc(tfree, 1)))
void *talloc(len_t size) {
#if TRACK_ALLOCS
    void *result = malloc(size + sizeof(mem_alloc_t));
#else
    void *result = malloc(size);
#endif

    if (result != NULL) {
#if TRACK_ALLOCS
        __track_alloc(result, size);
#endif
        // printf("CORE%i: allocated %i bytes. total=%ib, free=%i\n", get_core_num(), size, __alloc_total, __TOTAL_FREE - __alloc_total);
    } else {
        print_allocs_summary();
        panic("failed to allocate %i bytes");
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

// TODO: get rid of size here?
void tfree(void *obj) {
    if (obj != NULL) {
#if TRACK_ALLOCS
        __free_alloc(obj);
#else
        free(obj);
#endif
    } else {
        print_allocs_summary();
        panic("attempted to free null pointer");
        // warn("attempted to free null pointer");
    }
}

void *trealloc(void *obj, len_t size) {
    if (obj == NULL) {
        return talloc(size);
    } else {
        return realloc(obj, size);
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
        print_allocs_summary();
    }
    
    __alloc_frame = 0;
    __free_frame = 0;
    __alloc_count_frame = 0;
    __free_count_frame = 0;
#endif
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

void print_allocs_summary() {
#if TRACK_ALLOCS
    // info((char*)__alloc_summary_template, 
    //     __alloc_count_frame, __alloc_frame, 
    //     __free_count_frame, __free_frame,
    //     __alloc_count_frame - __free_count_frame, __alloc_frame - __free_frame,
    //     __alloc_count_total, __alloc_total, 
    //     __free_count_total, __free_total,
    //     __alloc_count_total - __free_count_total, __alloc_total - __free_total, 
    //     __largest_alloc->ptr, __largest_alloc->size, __largest_alloc->time);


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