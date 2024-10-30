#include "t3_common.h"
#include "t3/core.h"
#include "t3/time.h"
#include "t3/log.h"
#include "t3/containers/hashtable.h"
#include <stdarg.h>
#include <string.h>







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

static char __code_to_string_buf[32];

char *code_to_string(code_t os_code) {
    // TODO: maybe generate this?
    sprintf(__code_to_string_buf, "0x%x", os_code);
    return __code_to_string_buf;
}

WEAK char *hal_code_to_string(int native_code) {
    sprintf(__code_to_string_buf, "0x%x", native_code);
    return __code_to_string_buf;
}

code_t _try_os(code_t os_code, const char *file, int line, const char *function, const char *expression) {
    return hal_check_error(os_code, hal_sys_translate_os_code(os_code), false, NULL, 
        file, line, function, expression);
}

code_t _try_hal(int hal_code, const char *file, int line, const char *function, const char *expression) {
    return hal_check_error(hal_sys_translate_native_code(hal_code), hal_code, false, NULL, 
        file, line, function, expression);
}

WEAK code_t hal_check_error(code_t result, int native_err, bool panic_on_err, catch_t catch, const char *file, int line, 
    const char *function, const char *expression) {
    if (FAILURE) {
        printf("hal_check_error failed, code: 0x%x", result);
    #ifdef CONFIG_ESP_ERR_TO_NAME_LOOKUP
        printf(" (%s)", code_to_string(result));
    #endif //CONFIG_ESP_ERR_TO_NAME_LOOKUP
        printf(" at %p\n", __builtin_return_address(0));
        printf("file: \"%s\" line %d\nfunc: %s\nexpression: %s\n", file, line, function, expression);
        if (panic_on_err) {
            hal_panic("hal_check_error failed, os_code=0x%x (%s), native_code=0x$x (%s)", result, 
                code_to_string(result), native_err, hal_code_to_string(native_err));
        } else {
            error(result, "hal_check_error failed, os_code=0x%x (%s), native_code=0x$x (%s)", result, 
                code_to_string(result), native_err, hal_code_to_string(native_err));
        }
    }

    return result;
}

WEAK void hal_panic(const char *msg, ...) {
    va_list valist;
    va_start(valist, msg);

    printf("!!!!!!!!!! [PANIC] !!!!!!!!!!\n");
    printf(msg, valist);
    printf("!!!!!!!!!! [PANIC] !!!!!!!!!!\n");

    va_end(valist);

    while (1) {
        hal_nop();
    }
}