#pragma once


#include "t3_common.h"


#define TRACK_LARGEST_ALLOC 1
#define MEMLOG_VERBOSE 0


typedef struct {
    ticks_t time;
    len_t size;
    // TODO: do we need to track ptr? it should be calculable from the ptr to the mem_alloc?
    void *ptr;
} mem_alloc_t;

typedef struct {
    len_t alloc_count;
    len_t free_count;
    len_t allocd;
    len_t freed;
    len_t available;
} mem_stats_t;

typedef struct {
    mem_stats_t total;
    mem_stats_t frame;
    mem_stats_t last_frame;
#if TRACK_LARGEST_ALLOC
    mem_alloc_t *largest_alloc;
#endif
} alloc_stats_t;

typedef struct {
    alloc_stats_t *stats;
    void *(*alloc)(len_t size);
    void *(*alloc0)(len_t size);
    void (*free)(void *ptr);
    bool (*try_free)(void *ptr);
    void *(*realloc)(void *ptr, len_t size);
    void *(*realloc0)(void *ptr, len_t size);
    void *(*calloc)(len_t count, len_t size);
    void *(*cpy)(void *dest, const void *src, len_t len);
    char *(*strdup)(const char *str);
    char *(*strndup)(const char *str, len_t max_size);
    void *(*move)(void *, const void *, len_t);
    void *(*set) (void *, int, len_t);
} allocator_t;


extern const allocator_t *mem;
extern const allocator_t alloc_std;
extern const allocator_t alloc_os;


extern void *talloc(len_t size);
extern void *tcalloc(len_t count, len_t size);
extern bool try_realloc(void **obj, len_t size);
extern void *trealloc(void *obj, len_t size);
extern void tfree(void *obj);
extern bool try_free(void *obj);
// extern void *memt3copy(const void *src, len_t src_start, void *dest, len_t dest_start, len_t len);
// extern char *tstrdup(const char *str);