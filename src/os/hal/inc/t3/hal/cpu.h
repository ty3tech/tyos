#pragma once

#include "t3/hal/core.h"


typedef struct {
    inst_num_t core_num;
    void *impl;
} cpu_core_t;


extern code_t hal_cpu_core_init(cpu_core_t *cpu, inst_num_t core_num);
extern inst_num_t hal_cpu_get_core_num();
