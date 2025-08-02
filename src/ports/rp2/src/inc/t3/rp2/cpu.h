#pragma once


#include "t3/hal/cpu.h"


#if OS_CAPS(IO_CPU)

#ifndef CFG_RP2_CPU_CORE_DEADLOCK_VICTIM
#define CFG_RP2_CPU_CORE_DEADLOCK_VICTIM 1
#endif
#define RP2_DOORBELL_NUM_INVALID -1


typedef struct {
    cpu_core_t *base;
#if __RP2350__
    int doorbell_num;
#endif
    bool is_deadlock_victim;
} rp2_cpu_core_t;

void rp2_cpu_core1_reset();
inst_num_t get_other_core_num();
#if __RP2350__
bool rp2_cpu_doorbell_is_valid(int doorbell_num);
uint8_t rp2_cpu_get_doorbell_mask(rp2_cpu_core_t *rp2_core);
#endif

#endif