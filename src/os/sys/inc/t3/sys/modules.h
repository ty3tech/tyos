#pragma once

#include "t3/core.h"
#include "t3/io/board.h"

typedef uint32_t mod_id_t;

typedef struct __module {
    void(*init)(struct __module *mod);
    void(*start)(struct __module *mod);
    void(*stop)(struct __module *mod);
    bool is_running;
    void *impl;
} module_t;

extern module_t *module_load(board_t *board);