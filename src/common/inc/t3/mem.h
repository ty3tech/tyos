#pragma once


#include "t3_common.h"


// TODO: need to move these to a config
// 1: every allocation of alloc_os gets a header and is kept in a table. That is what
// knows who an allocation belongs to (mem_owner_stats, mem_free_owned) and what catches a
// free of something that was never allocated. Costs the header and a table entry for
// each allocation. 0: alloc_os is plain malloc and nothing is known about owners.
#define TRACK_ALLOCS 1
#define MEM_TRACK_CPU_CORE (HAL_CAPS(MULTICORE) && TRACK_ALLOCS && 0)
#define TRACK_LARGEST_ALLOC 0
#define MEMLOG_VERBOSE 0
#define VALIDATE_MEM_BOUNDS 0
#define PANIC_ON_MEM_ERRORS 1
#define MEMDBG_RETRY 1


typedef enum {
    MEM_TYPE_NONE = 0,
    MEM_TYPE_SRAM = 1,
    MEM_TYPE_FLASH = 2,
    MEM_TYPE_EEPROM = 4,
    MEM_TYPE_ALL = 7
} mem_type_t;

typedef enum {
    MEM_LOC_NONE = 0,
    MEM_LOC_ROM = 1,
    MEM_LOC_STATIC = 2,
    MEM_LOC_STACK = 4,
    MEM_LOC_HEAP = 8,
    MEM_LOC_FLASH = 16,
    MEM_LOC_RAM = MEM_LOC_STATIC | MEM_LOC_STACK | MEM_LOC_HEAP,
    MEM_LOC_ALL = ((MEM_LOC_FLASH * 2) - 1)
} mem_loc_t;

typedef struct {
    ptr_t start;
    ptr_t end;
} mem_bounds_t;

typedef ptr_t usr_ptr_t;

typedef struct {
    ticks_t time;
    // TODO: change size/ptr to be a mem_bounds instead?
    size_t size;
    // TODO: do we need to track ptr? it should be calculable from the ptr to the mem_alloc?
    usr_ptr_t ptr;
#if MEM_TRACK_CPU_CORE
    inst_num_t cpu_core;
#endif
    // Who was running when this was allocated: what the owner provider said (the current
    // process), NULL for the system. Used to account memory, not to free it.
    void *owner;
    // MEM_ALLOC_FLAG_*
    uint32_t flags;
} mem_alloc_t;

// The owner asked for this memory for itself (mem_alloc_owned). It is freed with its
// owner (mem_free_owned). Memory without this flag may be something the framework keeps
// on behalf of the owner and must not be freed behind its back.
#define MEM_ALLOC_FLAG_OWNED 0x01

// what is allocated for one owner right now
typedef struct {
    // everything that was allocated while the owner was running
    len_t count;
    size_t bytes;
    // the part of it that the owner asked for itself
    len_t owned_count;
    size_t owned_bytes;
} mem_owner_stats_t;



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
    void *(*alloc)(size_t size);
    void *(*alloc0)(size_t size);
    void (*free)(void *ptr);
    bool (*try_free)(void *ptr);
    void *(*realloc)(void *ptr, size_t size);
    void *(*realloc0)(void *ptr, size_t size);
    bool (*try_realloc)(ptr_t ptr, size_t size, bool zero_new_mem, ptr_t *reallocd_mem);
    void *(*calloc)(size_t count, size_t size);
    void *(*cpy)(void *dest, const void *src, size_t len);
    void *(*ccpy)(void *dest, const void *src, int terminator, size_t max_len);
    char *(*strdup)(const char *str);
    char *(*strndup)(const char *str, size_t max_size);
    void *(*move)(void *, const void *, size_t);
    void *(*set) (void *, int, size_t);
} allocator_t;


extern const allocator_t *mem;
extern const allocator_t alloc_std;
extern const allocator_t alloc_os;



bool mem_is_initialized();



#define ALLOCATOR_DEFAULT (mem != NULL ? mem : (mem_is_initialized() ? &alloc_os : &alloc_std))

#define MALLOC_FROM(_mem, _size) (_mem != NULL ? _mem->alloc(_size) : ALLOCATOR_DEFAULT->alloc(_size))
#define MALLOC0_FROM(_mem, _size) (_mem != NULL ? _mem->alloc0(_size) : ALLOCATOR_DEFAULT->alloc0(_size))
#define FREE_FROM(_mem, _ptr) (_mem != NULL ? _mem->free(_ptr) : ALLOCATOR_DEFAULT->free(_ptr))
#define TRY_FREE_FROM(_mem, _ptr) (_mem != NULL ? _mem->try_free(_ptr) : ALLOCATOR_DEFAULT->try_free(_ptr))
#define CALLOC_FROM(_mem, _count, _size) (_mem != NULL ? _mem->calloc(_count, _size) : ALLOCATOR_DEFAULT->calloc(_count, _size))
#define REALLOC_FROM(_mem, _ptr, _size) (_mem != NULL ? _mem->realloc(_ptr, _size) : ALLOCATOR_DEFAULT->realloc(_ptr, _size))
#define REALLOC0_FROM(_mem, _ptr, _size) ((_mem != NULL && _mem->realloc0 != NULL ? _mem->realloc0(_ptr, _size) : (ALLOCATOR_DEFAULT->realloc0 != NULL ? ALLOCATOR_DEFAULT->realloc0(_ptr, _size) : NULL)))
#define STRDUP_FROM(_mem, _str) (_mem != NULL ? _mem->strdup(_str) : ALLOCATOR_DEFAULT->strdup(_str))
#define STRNDUP_FROM(_mem, _str, _max) (_mem != NULL ? _mem->strndup(_str, _max) : ALLOCATOR_DEFAULT->strndup(_str, _max))
#define MEMCPY_FROM(_mem, _dest, _src, _len) (_mem != NULL ? _mem->cpy(_dest, _src, _len) : ALLOCATOR_DEFAULT->cpy(_dest, _src, _len))
#define MEMSET_FROM(_mem, _ptr, _val, _len) (_mem != NULL ? _mem->set(_ptr, _val, _len) : ALLOCATOR_DEFAULT->set(_ptr, _val, _len))
#define MEMMOVE_FROM(_mem, _dest, _src, _len) (_mem != NULL ? _mem->move(_dest, _src, _len) : ALLOCATOR_DEFAULT->move(_dest, _src, _len))
#define MEMCCPY_FROM(_mem, _dest, _src, _val, _len) (_mem != NULL ? _mem->ccpy(_dest, _src, _val, _len) : ALLOCATOR_DEFAULT->ccpy(_dest, _src, _val, _len))

#define MALLOC(_size) (mem != NULL ? mem->alloc(_size) : ALLOCATOR_DEFAULT->alloc(_size))
#define MALLOC0(_size) (mem != NULL ? mem->alloc0(_size) : ALLOCATOR_DEFAULT->alloc0(_size))
#define FREE(_ptr) (mem != NULL ? mem->free(_ptr) : ALLOCATOR_DEFAULT->free(_ptr))
#define TRY_FREE(_ptr) (mem != NULL ? mem->try_free(_ptr) : ALLOCATOR_DEFAULT->try_free(_ptr))
#define CALLOC(_count, _size) (mem != NULL ? mem->calloc(_count, _size) : ALLOCATOR_DEFAULT->calloc(_count, _size))
#define REALLOC(_ptr, _size) (mem != NULL ? mem->realloc(_ptr, _size) : ALLOCATOR_DEFAULT->realloc(_ptr, _size))
#define REALLOC0(_ptr, _size) ((mem != NULL && mem->realloc0 != NULL ? mem->realloc0(_ptr, _size) : (ALLOCATOR_DEFAULT->realloc0 != NULL ? ALLOCATOR_DEFAULT->realloc0(_ptr, _size) : NULL)))
#define STRDUP(_str) (mem != NULL ? mem->strdup(_str) : ALLOCATOR_DEFAULT->strdup(_str))
#define STRNDUP(_str, _max) (mem != NULL ? mem->strndup(_str, _max) : ALLOCATOR_DEFAULT->strndup(_str, _max))
#define MEMCPY(_dest, _src, _len) (mem != NULL ? mem->cpy(_dest, _src, _len) : ALLOCATOR_DEFAULT->cpy(_dest, _src, _len))
#define MEMSET(_ptr, _val, _len) (mem != NULL ? mem->set(_ptr, _val, _len) : ALLOCATOR_DEFAULT->set(_ptr, _val, _len))
#define MEMMOVE(_dest, _src, _len) (mem != NULL ? mem->move(_dest, _src, _len) : ALLOCATOR_DEFAULT->move(_dest, _src, _len))
#define MEMCCPY(_dest, _src, _val, _len) (mem != NULL ? mem->ccpy(_dest, _src, _val, _len) : ALLOCATOR_DEFAULT->ccpy(_dest, _src, _val, _len))
