#include "t3/rp2/core.h"
#include "t3/hal/cpu.h"
#include "t3/sys/proc.h"
#include "pico/multicore.h"


#if __RP2350__
#if OS_CAPS(IO_CPU)

code_t hal_cpu_init(cpu_t *cpu) {
    cpu->id = 0;

    // TODO: check if RISC-V cores are enabled or arm
    
    cpu->architecture = CPU_ARCHITECTURE_ARM;
    cpu->type = CPU_TYPE_ARM_CORTEX_M3;
    cpu->core_cnt = BOARD_CPU_CORE_COUNT;
    cpu->impl = NULL;

    return CODE_SUCCESS;
}

#endif
#endif
