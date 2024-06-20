#pragma once


#include "config.h"
#include "types.h"


// TODO: move more global shared logic here


void nop(void);
extern void hal_nop(void);
// extern int set_error_handler(jmp_buf *buf);
// void raise_error_msg(char *msg, ...);
extern code_t handle_code(code_t code);
extern bool try(code_t code);
extern bool try_catch(ex_handler_t catch, code_t code);


extern void raise_error_type(int err_type);
extern void raise_error_type_msg(int err_type, char *msg, ...);
extern void *talloc(len_t size);
extern void *trealloc(void *obj, len_t size);
extern void *tfree(void *obj);
extern void *tryfree(void *obj);
extern void *memt3copy(const void *src, len_t src_start, void *dest, len_t dest_start, len_t len);

inline bool has_flag(unsigned long flags, unsigned long flag) {
    return (flags & flag) == flag;
}

inline void set_flag(void *flags, unsigned long flag, bool on) {
    if (on) {
        *(unsigned long*)flags |= flag;
    } else {
        *(unsigned long*)flags &= ~flag;
    }
}

inline void toggle_flag(void *flags, unsigned long flag) {
    *(unsigned long*)flags ^= flag;
}