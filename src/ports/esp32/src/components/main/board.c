#include "t3/esp32/core.h"
#include "t3/hal/board.h"
#include "t3/io/board.h"
#include "hal/gdma_hal.h"
#include "driver/gpio.h"


typedef struct {
    board_t base;
} esp32_board_t;

esp32_board_t board_inst;

board_t *hal_board_create() {
    return &board_inst.base;
}

code_t hal_board_after_init(board_t *board) {
    // gpio_dump_io_configuration(stdout, SOC_GPIO_VALID_GPIO_MASK);
    
    return CODE_SUCCESS;
}

#if HAL_CAPS(DMA)
code_t hal_board_claim_available_dma_ch(struct __board *self, inst_num_t *dma_ch_out) {
    inst_num_t inst_num = hw_claims_find_available(&self->dma.claims);

    if (inst_num == INST_NUM_INVALID) {
        return error(CODE_CLAIM_FAIL, "no resources available");
    } else {
        code_t result = hw_claims_request(&self->dma.claims, inst_num);
        if (!FAILURE) {
            *dma_ch_out = inst_num;
        }
        return result;
    }
}
#endif