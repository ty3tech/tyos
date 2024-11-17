#pragma once

#include "t3/core.h"
#include "t3/mem.h"


__decl_initializer__(mem);


void __print_allocs_summary();
void mem_update_frame(frame_t frame);
len_t mem_available();
void mem_set_def_allocator(const allocator_t *allocator);