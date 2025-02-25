#pragma once


#include "t3/rp2/core.h"


#if HAL_CAPS(PIO)

#include "hardware/pio.h"

#define NUM_PIO_INSTANCES (NUM_PIOS * NUM_PIO_STATE_MACHINES)

typedef struct {
    PIO pio;
    inst_num_t pio_inst_num;
    inst_num_t sm_inst_num;
} pio_inst_t;

typedef struct {
    hw_claims_t claims;
    pio_inst_t instances[NUM_PIO_INSTANCES];
} pio_ctrl_t;


// void pio_inst_init(pio_inst_t *self, PIO pio, inst_num_t pio_inst_num, inst_num_t sm_inst_num);
void pio_ctrl_init(pio_ctrl_t *self);

#endif