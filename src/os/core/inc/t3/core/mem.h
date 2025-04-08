#pragma once

#include "t3/core.h"
#include "t3/mem.h"
#include "t3/containers/array.h"
#include "t3/containers/arraylist.h"


__decl_initializer__(mem);


typedef struct {
    arraylist_t *added;
    arraylist_t *removed;
} alloc_comparison_t;

size_t allocator_available(const allocator_t *allocator);
void allocator_update_frame(const allocator_t *allocator, frame_t frame);

void __print_allocs_summary(const allocator_t *allocator);
void mem_update_frame(frame_t frame);
size_t mem_available();
void mem_set_def_allocator(const allocator_t *allocator);

#if TRACK_ALLOCS
array_t *mem_get_allocs();
#endif