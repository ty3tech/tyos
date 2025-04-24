#pragma once

#include "t3/hal/cpu.h"
#include "t3/clock.h"


inst_num_t cpu_get_core_num();
code_t cpu_core_init(cpu_core_t *cpu, inst_num_t core_num);
// clk_t *cpu_get_clk(cpu_core_t *cpu);