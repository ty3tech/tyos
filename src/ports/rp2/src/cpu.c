#include "t3/rp2/core.h"
#include "t3/hal/cpu.h"
#include "t3/sys/proc.h"
#include "pico/multicore.h"


inst_num_t hal_cpu_get_core_num() {
    return get_core_num();
}

code_t hal_cpu_core_init(cpu_core_t *cpu, inst_num_t core_num) {
    // TODO: anything here?
    
    return CODE_SUCCESS;
}
