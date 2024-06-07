#include "t3/core.h"
#include "t3/time.h"
#include "t3/log.h"
#include <stdarg.h>
#include <string.h>

#define __KILOBYTE 1024
#define __MEGABYTE (__KILOBYTE * 1000)
#define __GIGABYTE (__MEGABYTE * 1000)

#define __TOTAL_RAM (1024 * 256)
#define __SYS_ALLOC (1024 * 10)
#define __TOTAL_FREE (__TOTAL_RAM - __SYS_ALLOC)


int __allocated_total = 0;
int __allocated_frame = 0;

__attribute__((malloc, malloc(tfree, 1)))
void *talloc(len_t size) {
    void *result = malloc(size);

    if (result != NULL) {
        __allocated_total += size;
        __allocated_frame += size;
        // printf("CORE%i: allocated %i bytes. total=%ib, free=%i\n", get_core_num(), size, __allocated_total, __TOTAL_FREE - __allocated_total);
    } else {
        raise_error_msgf("failed to allocate %i bytes!\n", size);
    }

    return result;
}

void tfree(void *obj, len_t size) {
    if (obj != NULL) {
        free(obj);
        __allocated_total -= size;
        __allocated_frame -= size;
        // printf("CORE%i: freed %i bytes. total=%ib, free=%i\n", get_core_num(), size, __allocated_total, __TOTAL_FREE - __allocated_total);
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
    if (__allocated_frame > 0) {
        info("<FRAME_ALLOC> frame %u: %i bytes allocated", frame, __allocated_frame);
        __allocated_frame = 0;
    } else if (__allocated_frame < 0) {
        info("<FRAME_ALLOC> frame %u: %i bytes freed", frame, __allocated_frame);
        __allocated_frame = 0;
    }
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

str_t strl(const char *text, str_len_t len) {
    if (text == NULL) {
        return (str_t){0};
    }

    char *null_term = memchr(text, '\0', TEXT_LEN);

    if (null_term != NULL) {
        if ((null_term - text) != len) {
            warn("string length %i does not match null terminator pos %i", len, null_term - text);
        }
    }

    return (str_t){
        .text = text,
        .null_term = null_term != NULL,
        .len = len,
    };
}

str_t str(const char *text) {
    if (text == NULL) {
        return (str_t){0};
    }

    char *null_term = memchr(text, '\0', TEXT_LEN);

    if (null_term == NULL) {
        return (str_t){0};
    }

    return (str_t){
        .text = text,
        .null_term = true,
        .len = null_term - text,
    };
}

char *chars(str_t str) {
    if (str.null_term) {

    }
    return str.text;
}

bool strempty(char *str) {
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