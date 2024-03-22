#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <setjmp.h> 
#include "pico/stdlib.h"
#include "hardware/divider.h"
#include "hardware/dma.h"
#include "t3/core.h"
#include "t3/log.h"

#define __KILOBYTE 1024
#define __MEGABYTE (__KILOBYTE * 1000)
#define __GIGABYTE (__MEGABYTE * 1000)

#define __TOTAL_RAM (1024 * 256)
#define __SYS_ALLOC (1024 * 10)
#define __TOTAL_FREE (__TOTAL_RAM - __SYS_ALLOC)




jmp_buf *_core_err_handler = NULL;
char _core_err_buffer[255];
size_t __allocated = 0;

static void handle_error(int retval) {
    if (_core_err_handler != NULL) {
        info("jumping to err_handler: %i", _core_err_handler);
        longjmp(*_core_err_handler, retval);
    }
}

int set_error_handler(jmp_buf *buf) {
    _core_err_handler = buf;
    info("err_handler set to: %i", _core_err_handler);
    return setjmp(*_core_err_handler);
}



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

void raise_error_type(int err_type) {
    // print_error_msg("ERROR[%i]", NULL);
    // handle_error(err_type);
}

void raise_error_type_msg(int err_type, char *msg, ...) {
    // va_list valist;
    // // va_start(valist, args);

    // print_error_msg("ERROR[%i]: %s");
    // handle_error(err_type);
}

static char *print_size(uint64_t bytes) {
    divmod_result_t r = hw_divider_divmod_u32(bytes, __KILOBYTE);
    if (r > UINT32_MAX) {
        printf("%ik %ib", r >> 32, r & UINT32_MAX);
    } else {
        printf("%ib");
    }
}

static void __print_mem() {
    printf("alloc total: %ib, free: %ib / %ib\n", __allocated, __TOTAL_FREE - __allocated, __TOTAL_FREE);
}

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

void *trealloc(void *obj, size_t size) {
    return realloc(obj, size);
}

void *tfree(void *obj, size_t size) {
    if (obj != NULL) {
        free(obj);
        __allocated -= size;
        // printf("CORE%i: freed %i bytes. total=%ib, free=%i\n", get_core_num(), size, __allocated, __TOTAL_FREE - __allocated);
    }
}


void *memt3copy(const void *src, size_t src_start, void *dest, size_t dest_start, size_t len) {
    return memcpy(dest + dest_start, src + src_start, len);
}