#pragma once


#include "t3/hal/cpu.h"


#if OS_CAPS(IO_CPU)



typedef struct {
    bool is_running;
    cpu_core_entry_t entry;
    ticks_t await_ready_timeout;
    void *entry_args;
    irq_t *sio_irq;
} rp2_cpu_core_state;

typedef struct {
    cpu_core_t *base;
#if __RP2350__
    int doorbell_num;
#endif
    bool is_deadlock_victim;
    rp2_cpu_core_state state;
} rp2_cpu_core_t;

void rp2_cpu_init();
void rp2_cpu_core1_reset();
inst_num_t get_other_core_num();
#if __RP2350__
bool rp2_cpu_doorbell_is_valid(int doorbell_num);
uint8_t rp2_cpu_get_doorbell_mask(rp2_cpu_core_t *rp2_core);
#endif

#endif