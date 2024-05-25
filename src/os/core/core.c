#include "t3/core.h"
#include <stdarg.h>

#define __KILOBYTE 1024
#define __MEGABYTE (__KILOBYTE * 1000)
#define __GIGABYTE (__MEGABYTE * 1000)

#define __TOTAL_RAM (1024 * 256)
#define __SYS_ALLOC (1024 * 10)
#define __TOTAL_FREE (__TOTAL_RAM - __SYS_ALLOC)




// jmp_buf *_core_err_handler = NULL;
// char _core_err_buffer[255];
size_t __allocated = 0;

// // static void handle_error(int retval) {
// //     if (_core_err_handler != NULL) {
// //         longjmp(*_core_err_handler, retval);
// //     }
// // }

// int set_error_handler(jmp_buf *buf) {
//     _core_err_handler = buf;
//     return setjmp(*_core_err_handler);
// }



// void raise_error_msg(char *msg, ...) {
//     va_list vl;
//     va_start(vl, msg);
//     void *a = va_arg(vl, void*);

//     if (a == NULL) {
//         printf("[ERROR] %s\n", msg);
//     } else {
//         int len = vsprintf(_core_err_buffer, msg, vl);
//         printf("[ERROR] %.*s\n", len, _core_err_buffer);
//     }

//     va_end(vl);
//     handle_error(-1);
// }

// void raise_error_type(int err_type) {
//     // print_error_msg("ERROR[%i]", NULL);
//     // handle_error(err_type);
// }

// void raise_error_type_msg(int err_type, char *msg, ...) {
//     // va_list valist;
//     // // va_start(valist, args);

//     // print_error_msg("ERROR[%i]: %s");
//     // handle_error(err_type);
// }

__attribute__((malloc, malloc(tfree, 1)))
void *talloc(size_t size) {
    void *result = malloc(size);

    if (result != NULL) {
        __allocated += size;
        // printf("CORE%i: allocated %i bytes. total=%ib, free=%i\n", get_core_num(), size, __allocated, __TOTAL_FREE - __allocated);
    } else {
        raise_error_msgf("failed to allocate %i bytes!\n", size);
    }

    return result;
}

void tfree(void *obj, size_t size) {
    if (obj != NULL) {
        free(obj);
        __allocated -= size;
        // printf("CORE%i: freed %i bytes. total=%ib, free=%i\n", get_core_num(), size, __allocated, __TOTAL_FREE - __allocated);
    }
}


void *trealloc(void *obj, size_t size) {
    if (obj == NULL) {
        return talloc(size);
    } else {
        return realloc(obj, size);
    }
}



// void *memt3copy(const void *src, size_t src_start, void *dest, size_t dest_start, size_t len) {
//     return memcpy(dest + dest_start, src + src_start, len);
// }


__attribute__((malloc, malloc(bytes_free, 1)))
bytes_t *bytes_alloc(size_t len) {
    bytes_t *bytes = talloc(sizeof(bytes_t));
    bytes_init(bytes, talloc(sizeof(byte_t) * len), len);
    return bytes;
}

bytes_t *bytes_wrap(byte_t *buf, size_t len) {
    bytes_t *bytes = talloc(sizeof(bytes_t));
    bytes_init(bytes, buf, len);
    return bytes;
}

void bytes_init(bytes_t *bytes, byte_t *buf, size_t len) {
    bytes->buf = buf;
    bytes->size = len;
}

code_t bytes_realloc(bytes_t *self, size_t new_len) {
    byte_t *new_buf = trealloc(self->buf, new_len);
    if (new_buf != NULL) {
        self->buf = new_buf;
        self->size = new_len;
        return CODE_SUCCESS;
    } else {
        return CODE_ERROR;
    }
}

code_t bytes_grow(bytes_t *self, size_t add_len) {
    return bytes_realloc(self, self->size + add_len);
}

code_t bytes_shrink(bytes_t *self, size_t sub_len) {
    return bytes_realloc(self, self->size - sub_len);
}

bytes_t *bytes_view(bytes_t *self, size_t start, size_t end) {
    if (self != NULL) {
        if (end > self->size) {
            end = self->size;
        }

        if (start > end) {
            start = end;
        }

        size_t len = end - start;
        if (len > 0) {
            bytes_t *slice = talloc(sizeof(bytes_t));
            slice->size = len;
            slice->buf = self->buf + start;
            return slice;
        }
    }
    
    return NULL;
}

int bytes_free(bytes_t *self) {
    if (self != NULL) {
        int freed = self->size + sizeof(bytes_t);
        tfree(self->buf, self->size);
        tfree(self, sizeof(bytes_t));
        return freed;
    } else {
        return CODE_NULL_REF;
    }
}

__attribute__((weak)) void hal_nop(void) {
    asm volatile("nop");
}

void nop(void) {
    hal_nop();
}