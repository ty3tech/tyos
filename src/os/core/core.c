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
static len_t __alloc_count = 0;
static len_t __free_count = 0;

static int __allocated_total = 0;
static int __freed_total = 0;
static int __allocated_cur = 0;

static int __allocated_frame = 0;
static int __freed_frame = 0;
static int __frame_cur = 0;

static void __validate_allocs() {
    if ((__allocated_total - __freed_total) != __allocated_cur) {
        warn("memory tracking error: total_alloc=%i, total_freed=%i, total_cur=%i", __allocated_total, __freed_total, __allocated_cur);
    }

    if ((__allocated_frame - __freed_frame) != __frame_cur) {
        warn("memory tracking error: frame_alloc=%i, frame_freed=%i, frame_cur=%i", __allocated_frame, __freed_frame, __frame_cur);
    }
}

// TODO: create mem_alloc struct to track memory usage in debug
static void __track_alloc(void *ptr, len_t size) {
    __alloc_count++;
    __allocated_total += size;
    __allocated_cur += size;
    
    __allocated_frame += size;
    __frame_cur += size;

    __validate_allocs();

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

    hashtable_insert(&__allocs, ptr, alloc);
}

static mem_alloc_t *__free_alloc(void *ptr, len_t size) {
    mem_alloc_t *alloc;

    // TODO: should we bother checking hashtable_is_init or assume it is, 
    // meaning talloc has been called at least once by now?
    // if (!hashtable_is_initialized(&__allocs)) {
    //     hashtable_init(&__allocs, sizeof(ptr_t) * 50, sizeof(ptr_t), HASHTABLE_DEF_HASH_FN, hash_key_compare_by_val, HASHTABLE_DEF_FLAGS);
    // }

#if TRACK_ALLOC_BEFORE
    // alloc data is stored before the ptr
    if (hashtable_try_get(&__allocs, ptr - sizeof(mem_alloc_t), (void**)&alloc) && alloc != NULL) {
#else
    // alloc data is stored after the ptr
    if (hashtable_try_get(&__allocs, ptr, (void**)&alloc) && alloc != NULL) {
#endif
        if (alloc->size != size) {
            warn("freed size %i does not match allocated size %i for obj %p", size, alloc->size, ptr);
        }
        
#if TRACK_ALLOC_BEFORE
        free(ptr - sizeof(mem_alloc_t));
#else
        free(ptr);
#endif
        __free_count++;

        __freed_total += alloc->size;
        __allocated_cur -= alloc->size;

        __freed_frame += alloc->size;
        __frame_cur -= alloc->size;

        __validate_allocs();

        hashtable_remove(&__allocs, ptr);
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
        // printf("CORE%i: allocated %i bytes. total=%ib, free=%i\n", get_core_num(), size, __allocated_total, __TOTAL_FREE - __allocated_total);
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
void tfree(void *obj, len_t size) {
    if (obj != NULL) {
#if TRACK_ALLOCS
        __free_alloc(obj, size);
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
    if (__allocated_frame > 0) {
        info("<FRAME_ALLOC> frame %u: %i bytes allocated", frame, __allocated_frame);
    } else if (__allocated_frame < 0) {
        info("<FRAME_ALLOC> frame %u: %i bytes freed", frame, __allocated_frame);
    }
    __allocated_frame = 0;
    __freed_frame = 0;
    __frame_cur = 0;
#endif
}

void print_allocs_summary() {
#if TRACK_ALLOCS
    info("alloc count: %i, free count: %i, active count: %i", __alloc_count, __free_count, __alloc_count - __free_count);
    info("total alloc: %i, total freed: %i, total cur: %i", __allocated_total, __freed_total, __allocated_cur);
    info("frame alloc: %i, frame freed: %i, frame cur: %i", __allocated_frame, __freed_frame, __frame_cur);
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
        tfree((void *)str->text, str->len + 1);
        str->was_allocated = false;
    }
    stra(str, NULL);
}