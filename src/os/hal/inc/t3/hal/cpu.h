#pragma once

#include "t3/hal/core.h"
#include "t3/hal/irq.h"
#if OS_CAPS(SYS_PROC)
#include "t3/containers/sortlist.h"
#endif
#if OS_CAPS(CORE_EVENTS)
#include "t3/core/events.h"
#endif


#if OS_CAPS(IO_CPU)

typedef struct __cpu cpu_t;
typedef struct __cpu_core cpu_core_t;
typedef struct __proc proc_t;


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
    CPU_TYPE_ARM_CORTEX_M0plus,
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
    code_t result;
    code_t(*main)(void *args);
#if OS_CAPS(CORE_EVENTS)
    event_t on_proc_added;
    event_t on_proc_removed;
    event_t on_idle;
#endif
#if OS_CAPS(IO_IRQ)
    irq_mask_tr active_irqs; // bitmask of active irqs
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
    proc_t *active_proc;
    proc_t *entry_proc;
} cpu_t;

extern code_t hal_cpu_init(cpu_t *cpu);
extern cpu_id_t hal_cpu_get_id();

extern code_t hal_cpu_core_init(cpu_core_t *core);
extern inst_num_t hal_cpu_get_core_num();
// called when a cpu core has become empty of processes
extern code_t hal_cpu_core_empty(cpu_core_t *core);
extern cpu_t *hal_cpu_get_current();



#if OS_CAPS(SYS_PROC)

struct __proc;

typedef enum {
    PROC_STATUS_INIT,
    PROC_STATUS_READY,
    PROC_STATUS_STARTING,
    PROC_STATUS_RUNNING,
    PROC_STATUS_PAUSED,
    PROC_STATUS_SLEEPING,
    PROC_STATUS_IDLE,
    PROC_STATUS_STOP_REQUESTED,
    PROC_STATUS_STOPPING,
    PROC_STATUS_STOPPED,
    PROC_STATUS_DISPOSING,
    PROC_STATUS_DISPOSED,
} proc_status_t;

// TODO: determine if this is needed or safe... procs should eventually run autonomously
// and each scheduler will interrupt the current proc and switch context when needed
typedef enum {
    PROC_RUN_MODE_SYNCHRONOUS,
    PROC_RUN_MODE_ASYNCHRONOUS,
} proc_run_mode_t;

typedef id32_t proc_id_t;
typedef code_t(*proc_handler_t)(struct __proc *proc);
typedef code_t(*proc_error_handler_t)(struct __proc *self, code_t error_code);

#define PROC_ID_INVALID ID32_INVALID
#define CPU_ID_INVALID 0xff
#define CPU_ID_NONE 0xfe
#define CPU_ID_ANY 0xfd
#define CPU_ID_ALL 0xfc

// TODO: hal compatible async lock
typedef struct {
    struct __proc *proc;
    bool is_locked;
} async_lock_t;

// supports prioritizable_i interface
typedef struct __proc {
    priority_t priority;
    proc_id_t id;
    cpu_core_t *cpu_core;
    proc_run_mode_t run_mode;
#if OS_CAPS(SYS_IPC)
    stream_t ipc_stream;
#endif
    proc_handler_t proc_init;
    proc_handler_t proc_start;
    proc_handler_t proc_update;
    proc_handler_t proc_stop;
    proc_handler_t proc_dispose;
    proc_error_handler_t proc_error;
    code_t retval;
    proc_status_t status;
    ticks_t last_status_change;
    void *state;
    void *impl;
} proc_t;



extern proc_t main_proc;


extern code_t hal_proc_init(proc_t *self);
extern code_t hal_proc_run_async(proc_t *self);
extern void hal_proc_sleep(proc_t *self, ticks_t ticks);
extern code_t hal_proc_exit(proc_t *self);
extern code_t hal_proc_reset(proc_t *self);

#endif

#endif

