#pragma once


#include "t3_common.h"



typedef struct {
    void *(*alloc)(len_t size);
    void *(*alloc0)(len_t size);
    void (*free)(void *ptr);
    bool (*try_free)(void *ptr);
    void *(*realloc)(void *ptr, len_t size);
    void *(*realloc0)(void *ptr, len_t size);
    void *(*calloc)(len_t count, len_t size);
    void *(*cpy)(void *dest, const void *src, len_t len);
    char *(*strdup)(const char *str);
    void *(*move)(void *, const void *, len_t);
    void *(*set) (void *, int, len_t);
} allocator_t;


extern allocator_t mem;
extern const allocator_t alloc_std;
extern const allocator_t alloc_os;


extern void *talloc(len_t size);
extern void *tcalloc(len_t count, len_t size);
extern bool try_realloc(void **obj, len_t size);
extern void *trealloc(void *obj, len_t size);
extern void tfree(void *obj);
extern bool try_free(void *obj);
extern void *memt3copy(const void *src, len_t src_start, void *dest, len_t dest_start, len_t len);
extern char *tstrdup(const char *str);