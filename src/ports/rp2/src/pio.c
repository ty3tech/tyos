#include "t3/rp2/pio.h"


#if HAL_CAPS(PIO)

void pio_inst_init(pio_inst_t *self, inst_num_t pio_inst_num, inst_num_t sm_inst_num) {
    self->pio = PIO_INSTANCE(pio_inst_num);
    self->sm_inst_num = sm_inst_num;
    self->pio_inst_num = pio_inst_num;
}

void pio_ctrl_init(pio_ctrl_t *self) {
    hw_claims_init(&self->claims, 0, NUM_PIO_INSTANCES);
    inst_num_t pio_inst_num;
    inst_num_t sm_inst_num;

    for (int i = 0; i < NUM_PIO_INSTANCES; i++) {
        pio_inst_num = i / NUM_PIO_STATE_MACHINES;
        sm_inst_num = i % NUM_PIO_STATE_MACHINES;
        pio_inst_init(&self->instances[i], pio_inst_num, sm_inst_num);
    }
}

#endif