#include "t3_common.h"
#include "t3/core.h"
#include "t3/core/time.h"
#include "t3/core/log.h"
#include "t3/core/containers/hashtable.h"
#include <stdarg.h>
#include <string.h>



code_t _os_code;
int _native_code;
const char STR_TERM = '\0';

WEAK void hal_nop(void) {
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
code_t strla(str_t *self, char_t *text, str_len_t len) {
    if (self->was_allocated) {
        str_dispose(self);
    }
    
    if (strempty(text)) {
        if (len > 0) {
            // create empty but allocated string of length len
            self->text = mem->alloc(sizeof(char) * (len + 1));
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

    char_t *null_term = memchr(text, '\0', TEXT_LEN);

    self->text = text;
    self->null_term = (null_term != NULL);
    self->len = len;
    self->was_allocated = false;

    if (null_term != NULL) {
        if ((null_term - text) != len) {
            // string is not null terminated, or is a substring. copy into new buffer
            char_t *buf = mem->alloc(len + 1);
            strncpy(buf, text, len);
            buf[len] = '\0';
            self->text = buf;
            self->was_allocated = true;
            // warn("string length %i does not match null terminator pos %i", len, null_term - text);
        }
    }

    return CODE_SUCCESS;
}

str_t strl(char_t *text, str_len_t len, bool copy_text) {
    str_t result = STR_EMPTY;
    if (text != NULL) {
        char_t *null_term = NULL;
        null_term = memchr(text, '\0', len);
        str_len_t actual_len = (null_term == NULL) ? len : null_term - text;

        if (copy_text) {
            result.text = mem->alloc(actual_len + 1);
            null_term = memcpy(result.text, text, actual_len);
            result.was_allocated = true;
        } else {
            result.text = text;
            result.was_allocated = false;
        }

        if (null_term == NULL) {
            // string was not null terminated, or longer than len. terminate what we have
            result.text[actual_len] = '\0';
        }
        result.null_term = true;
        result.len = actual_len;
    }
    return result;
}

code_t stra(str_t *self, char_t *text) {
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

    char_t *null_term = memchr(text, '\0', TEXT_LEN);

    if (null_term == NULL) {
        return error(CODE_PARSE_FAIL, "string not null terminated: %s", str);
    }

    self->text = text;
    self->null_term = true;
    self->len = null_term - text;
    self->was_allocated = false;

    return CODE_SUCCESS;
}

str_t str(char_t *text, bool copy_text) {
    if (text == NULL) {
        return (str_t){0};
    }

    str_t result = {0};
    char_t *null_term = memchr(text, '\0', TEXT_LEN);

    if (copy_text) {
        if (null_term == NULL) {
            result.text = mem->alloc(TEXT_LEN);
            strlcpy(result.text, text, TEXT_LEN - 1);
            result.text[TEXT_LEN - 1] = '\0';
            result.len = TEXT_LEN - 1;
        } else {
            result.text = mem->alloc(null_term - text + 1);
            strncpy(result.text, text, null_term - text);
            result.text[null_term - text] = '\0';
            result.len = null_term - text;
        }

        result.null_term = true;
        result.was_allocated = true;
    } else {
        result.text = text;
        if (null_term == NULL) {
            result.null_term = false;
            result.len = TEXT_LEN;
        } else {
            result.null_term = true;
            result.len = null_term - text;
        }
        result.was_allocated = false;
    }

    return result;

    // code_t code = stra(&result, text);
    // if (code != CODE_SUCCESS) {
    //     return (str_t){0};
    // } else {
    //     return result;
    // }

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

bool strempty(char_t *str) {
    return str == NULL || strnlen(str, 1) == 0 || str[0] == '\0';
}

len_t strsize(char_t *str) {
    if (str == NULL) {
        // null string is serialized as a single \0 byte
        return sizeof(char_t);
    }

    // strings are serialized with a size byte before them to ensure null termination is not necessary
    len_t len = strnlen(str, 0xfe) + 1;

    return sizeof(char_t) * len;
}

char_t *strclone(char_t *src) {
    if (src == NULL) {
        return NULL;
    }

    len_t len = strnlen(src, 0xfe) + 1;

    char_t *dest = mem->alloc(len);
    strncpy(dest, src, len - 1);
    dest[len - 1] = '\0';
    return dest;   
}

char_t *strlclone(char_t *src, len_t len) {
    if (src == NULL) {
        return NULL;
    }

    if (src[len] == '\0') {
        return strclone(src);
    }

    char_t *dest = mem->alloc(len + 1);
    strncpy(dest, src, len);
    dest[len] = '\0';
    return dest;   
}

void str_dispose(str_t *str) {
    if (str->was_allocated) {
        mem->free((void *)str->text);
        str->was_allocated = false;
    }
    stra(str, NULL);
}

const char *code_to_string(code_t os_code) {
    // TODO: maybe generate this?
    return "?";
}

WEAK const char_t *hal_code_to_string(int native_code) {
    return "?";
}

code_t _try_os(code_t os_code, void *stack_ptr, const char_t *file, int line, 
    const char_t *function, const char_t *expression) {
    return handle_error_code(os_code, hal_sys_translate_os_code(os_code), false, NULL, 
        stack_ptr, file, line, function, expression);
}

code_t _try_hal(int hal_code, void *stack_ptr, const char_t *file, int line, 
    const char_t *function, const char_t *expression) {
    return handle_error_code(hal_sys_translate_native_code(hal_code), hal_code, false, NULL, 
        stack_ptr, file, line, function, expression);
}

WEAK code_t handle_error_code(code_t result, int native_err, bool panic_on_err, catch_t catch, 
    void *stack_ptr, const char_t *file, int line, 
    const char_t *function, const char_t *expression) {
    if (FAILURE) {
        if (catch != NULL) {
            ex_t ex = {
                .os_code = result,
                .os_code_str = code_to_string(result),
                .native_code = native_err,
                .native_code_str = hal_code_to_string(native_err),
                .stack_ptr = stack_ptr,
                .file = file,
                .line = line,
                .function = function,
                .expression = expression
            };
            code_t retry = catch(&ex);

            if (retry >= SUCCESS) {
                return retry;
            }
        }
        heading1("BEGIN handle_error_code");
        if (panic_on_err) {
            panic("handle_error_code failed at %p    %pos_code=0x%x (%s), native_code=0x%x (%s)\nfile: \"%s %d:1\"\nfunc: %s\nexpression: %s\n", 
                stack_ptr, __builtin_return_address(0),
                result, code_to_string(result), native_err, hal_code_to_string(native_err),
                file, line, function, expression);
        } else {
            error(result, "handle_error_code failed at %p    %pos_code=0x%x (%s), native_code=0x%x (%s)\nfile: \"%s %d:1\"\nfunc: %s\nexpression: %s\n", 
                stack_ptr, __builtin_return_address(0),
                result, code_to_string(result), native_err, hal_code_to_string(native_err),
                file, line, function, expression);
        }
        heading2("END handle_error_code");
    }

    return result;
}

void panic(char_t *msg, ...) {
    va_list valist;
    va_start(valist, msg);

    error(CODE_PANIC, "!!!!!!!!!! [PANIC] !!!!!!!!!!");
    error(CODE_PANIC, msg, valist);
    error(CODE_PANIC, "!!!!!!!!!! [PANIC] !!!!!!!!!!");

    va_end(valist);

    hal_panic();
}

WEAK void hal_panic() {
    while (1) {
        hal_nop();
    }
}