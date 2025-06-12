#pragma once

#include "t3/hal/core.h"
#if OS_CAPS(SYS_PROC)
#include "t3/containers/sortlist.h"
#endif
#if OS_CAPS(CORE_EVENTS)
#include "t3/core/events.h"
#endif


typedef struct __cpu cpu_t;
typedef struct __cpu_core cpu_core_t;


typedef enum {
    CPU_ARCHITECTURE_UNKNOWN,
    CPU_ARCHITECTURE_ARM,
    CPU_ARCHITECTURE_X86,
    CPU_ARCHITECTURE_X86_64,
    CPU_ARCHITECTURE_RISCV,
    CPU_ARCHITECTURE_MIPS,
    CPU_ARCHITECTURE_PPC,
} cpu_architecture_t;

typedef enum {
    CPU_TYPE_UNKNOWN,
    CPU_TYPE_ARM_CORTEX_M0,
    CPU_TYPE_ARM_CORTEX_M3,
    CPU_TYPE_ARM_CORTEX_M4,
    CPU_TYPE_ARM_CORTEX_M7,
    CPU_TYPE_ARM_CORTEX_A53,
    CPU_TYPE_ARM_CORTEX_A72,
} cpu_type_t;

typedef id8_t cpu_id_t;

typedef struct __cpu_core {
    cpu_t *cpu;
    // unique identifier for each cpu core, combining the cpu id and core number
    // for single-cpu systems, this is simply the core number since there is only one cpu
    // for multi-cpu systems, this is the ((cpu_id * CORES_PER_CPU) + core number)
    // and the cpu-specific core number is in the core_num field
    id8_t id;
#if BOARD_CPU_CORE_COUNT > 1
    // only applicable for multi-core cpu systems
    inst_num_t core_num;
#endif
#if OS_CAPS(SYS_PROC)
    sortlist_t procs;
#endif
    // indicates if the core is currently active (initialized and running processes)
    bool is_active;
    code_t result;
    code_t(*main)(void *args);
#if OS_CAPS(CORE_EVENTS)
    event_t on_proc_added;
    event_t on_proc_removed;
    event_t on_idle;
#endif
    impl_t impl;
} cpu_core_t;

typedef struct __cpu {
    cpu_id_t id;
    cpu_architecture_t architecture;
    cpu_type_t type;
    inst_num_t core_cnt;
    cpu_core_t cores[BOARD_CPU_CORE_COUNT];
    impl_t impl;
} cpu_t;

extern code_t hal_cpu_init(cpu_t *cpu);
extern cpu_id_t hal_cpu_get_id();

extern code_t hal_cpu_core_init(cpu_core_t *core);
extern inst_num_t hal_cpu_get_core_num();
// called when a cpu core has become empty of processes
extern code_t hal_cpu_core_empty(cpu_core_t *core);
