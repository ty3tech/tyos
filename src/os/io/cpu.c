#include "t3/io/cpu.h"


// TODO: support for multiple CPU's?? doesn't seem likely but you never know


inst_num_t cpu_get_core_num() {
    return hal_cpu_get_core_num();
}

code_t cpu_core_init(cpu_core_t *cpu, inst_num_t core_num) {
    cpu->core_num = core_num;
    cpu->impl = NULL;
    return hal_cpu_core_init(cpu, core_num);
}