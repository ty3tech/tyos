#pragma once

#include "t3/core/time.h"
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


typedef code_t (*cpu_core_entry_t)(void *args);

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
    proc_t *active_proc;
#endif
    code_t result;
    cpu_core_entry_t main;
#if OS_CAPS(CORE_EVENTS)
    event_t on_proc_added;
    event_t on_proc_removed;
    event_t on_idle;
#endif
#if OS_CAPS(CORE_TIMED_FUNCS)
    sortlist_t timed_funcs;
    timed_func_t *exec_timed_func;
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
    // proc_t *active_proc;
    // proc_t *entry_proc;
} cpu_t;

extern code_t hal_cpu_init(cpu_t *cpu);
extern cpu_id_t hal_cpu_get_id();

extern code_t hal_cpu_core_init(cpu_core_t *core);
extern inst_num_t hal_cpu_get_core_num();
// called when a cpu core has become empty of processes
extern code_t hal_cpu_core_empty(cpu_core_t *core);
extern cpu_t *hal_cpu_get_current();
extern code_t hal_cpu_core_run(inst_num_t core_num, cpu_core_entry_t entry_func, bool force, ticks_t await_ready_timeout, void *entry_args);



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
    // the proc has yielded, either voluntarily or involuntarily, and it waiting to be resumed
    PROC_STATUS_YIELDING,
    // the proc is being resumed after yielding and needs it's context restored
    PROC_STATUS_RESUMING,
    PROC_STATUS_STOP_REQUESTED,
    PROC_STATUS_STOPPING,
    PROC_STATUS_STOPPED,
    PROC_STATUS_DISPOSING,
    PROC_STATUS_DISPOSED,
} proc_status_t;

// TODO: determine if this is needed or safe... procs should eventually run autonomously
// and each scheduler will interrupt the current proc and switch context when needed
typedef enum {
    // synchronous procs run in the context of the cpu core and block it running procedurally
    // until they yield or exit. this does not mean they cannot be interrupted by the scheduler,
    // it simply means they have an entry function and run to completion unless interrupted
    // by the scheduler.
    PROC_RUN_MODE_SYNCHRONOUS,
    // asynchronous procs implement an update function that is called by the scheduler/os on each
    // frame, and generally yield control back to the scheduler when they are done processing for that frame.
    // this is the preferred method for most procs as it allows for better multitasking and
    // responsiveness, as well as easier integration with other asynchronous systems like IO and networking.
    // this does not mean they cannot have an entry function, but it is not required. 
    // it is also not guaranteed that the update function will not be interrupted by the scheduler 
    // if it runs too long, so async procs should be designed to have lightweight update functions,
    // and are generally more callback/event/timer driven and responsive to external events.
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

// supports prioritizable_i interface: `priority` has to be the first member, the list of
// procs of a core is sorted with prioritizable_compare, which reads it from there. (`name`
// was first for a while, and the list was sorted by a byte of that pointer.)
typedef struct __proc {
    priority_t priority;
    char *name;
    proc_id_t id;
    cpu_core_t *cpu_core;
    proc_run_mode_t run_mode;
    ticks_t start_time; // ticks when the proc was started
    ticks_t cpu_time; // total cpu time used by the proc
    ticks_t yield_time; // total cpu time yielded, either voluntarily or not, by the proc
    ticks_t update_start; // ticks when the last update started
    ticks_t yield_start; // ticks when the last yield started
    // cpu time credit for the proc, used in determining when it should be scheduled next
    // this is accumulated over time based on the proc's priority and the system load
    // and is decremented when the proc is scheduled to run
    // certain actions such as actively yielding may also increase the credit,
    // conversely, blocking on IO or other waits may decrease it
    int64_t cpu_credit;
#if OS_CAPS(SYS_IPC)
    stream_t ipc_stream;
#endif
    proc_handler_t proc_init;
    proc_handler_t proc_start;
    proc_handler_t proc_update;
    proc_handler_t proc_stop;
    proc_handler_t proc_dispose;
    proc_error_handler_t proc_error;
    // the exit code. CODE_IN_PROGRESS until the proc has ended.
    code_t retval;
    proc_status_t status;
    ticks_t last_status_change;
    // The standard streams: where the proc reads its input and writes its output and its
    // error messages. Any of them can be NULL. A proc gets the ones of the proc that
    // creates it unless it is given others (proc_config_t), so what a shell starts writes
    // to the terminal of that shell. They belong to whoever set them, the proc only uses
    // them. Logging (info(), error(), ...) does not go here.
    struct __stream *in;
    struct __stream *out;
    struct __stream *err;
    // The arguments the proc was started with, argv[0] is its name. Owned by the proc
    // (proc_set_args copies them) and freed when it has ended. argc is 0 without any.
    int argc;
    char **argv;
    // After the proc has ended: allocations that were made while it ran, were not its
    // own (proc_alloc) and were still there. Either the framework keeps them for good
    // reason or they leaked. See proc_exit.
    uint32_t left_count;
    uint32_t left_bytes;
#if OS_CAPS(CORE_EVENTS)
    // emitted once when the proc has ended, before it is disposed.
    // [sender] proc_t*, the exit code is in its retval. Subscriptions end with the proc.
    event_t on_exit;
#endif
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

