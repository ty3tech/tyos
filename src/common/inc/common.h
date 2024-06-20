#pragma once


#include "config.h"
#include "types.h"


extern equality_comparer_t compare_by_ref;
extern equality_comparer_t compare_by_val;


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
extern bool *try_realloc(void **obj, len_t size);
extern void *trealloc(void *obj, len_t size);
extern void *tfree(void *obj);
extern void *try_free(void *obj);
extern void *memt3copy(const void *src, len_t src_start, void *dest, len_t dest_start, len_t len);

extern bool has_flag(unsigned long flags, unsigned long flag);
extern void set_flag(void *flags, unsigned long flag, bool on);
extern void toggle_flag(void *flags, unsigned long flag);
extern unsigned char flag_count(unsigned long flags);

#define MAX_INT_VALUE(int_value) ((1 << (int_value * 8)) - 1)
#define MAX_TYPE_VALUE(type) MAX_INT_VALUE(sizeof(type))