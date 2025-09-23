#pragma once

#include "t3/core.h"
#include "t3/mem.h"
#include "t3/containers/array.h"
#include "t3/containers/arraylist.h"



typedef struct {
    arraylist_t *added;
    arraylist_t *removed;
} alloc_comparison_t;

// TODO: implement memory transactions, a simple mechanism to group multiple allocations and frees together
// so that they can be rolled back if needed. this is useful for complex operations that may
// fail partway through and need to clean up after themselves
typedef struct {
    arraylist_t *allocs;
    arraylist_t *frees;
} mem_transaction_t;

void init_mem();

size_t allocator_available(const allocator_t *allocator);
void allocator_update_frame(const allocator_t *allocator, frame_t frame);

void __print_allocs_summary(const allocator_t *allocator);
void mem_update_frame(frame_t frame);
size_t mem_available();
void mem_set_def_allocator(const allocator_t *allocator);


#define PTR_VALID_RAM(_ptr) (ptr_verify((ptr_t)_ptr, MEM_LOC_RAM, NULL) == CODE_SUCCESS)
#define PTR_VALID_HEAP(_ptr) (ptr_verify((ptr_t)_ptr, MEM_LOC_HEAP, NULL) == CODE_SUCCESS)
#define PTR_VALID_STACK(_ptr) (ptr_verify((ptr_t)_ptr, MEM_LOC_STACK, NULL) == CODE_SUCCESS)
#define PTR_VALID_STATIC(_ptr) (ptr_verify((ptr_t)_ptr, MEM_LOC_STATIC, NULL) == CODE_SUCCESS)
#define PTR_VALID_ROM(_ptr) (ptr_verify((ptr_t)_ptr, MEM_LOC_ROM, NULL) == CODE_SUCCESS)
#define PTR_VALID_FLASH(_ptr) (ptr_verify((ptr_t)_ptr, MEM_LOC_FLASH, NULL) == CODE_SUCCESS)
#define PTR_VALID(_ptr) (ptr_verify((ptr_t)_ptr, MEM_LOC_ALL, NULL) == CODE_SUCCESS)

code_t ptr_verify(ptr_t ptr, mem_loc_t valid_locs, mem_alloc_t **out_alloc);
mem_type_t ptr_get_type(ptr_t ptr);
mem_loc_t ptr_get_loc(ptr_t ptr);

code_t mem_bounds_verify(mem_bounds_t *self, mem_loc_t valid_locs);
mem_type_t mem_bounds_get_type(mem_bounds_t *self);
mem_loc_t mem_bounds_get_loc(mem_bounds_t *self);
size_t mem_bounds_get_len(mem_bounds_t *self);


#define MEM_BOUNDS(_start, _end) ((mem_bounds_t){.start = (ptr_t)_start, .end = (ptr_t)_end})
#define MEM_REGION(_start, _size) ((mem_bounds_t){.start = (ptr_t)_start, .end = ((ptr_t)_start + (size_t)_size)})
#define MEM_BOUNDS_LEN(_bounds) ((size_t)(_bounds.end - (size_t)_bounds.start))


#if TRACK_ALLOCS
array_t *mem_get_allocs();
#endif