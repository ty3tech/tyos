#pragma once

#include "t3/rp2/core.h"
#include "t3/hal/io.h"
#include "t3/hal/board.h"
#include "t3/rp2/pio.h"


typedef struct {
    struct __board *base;
#if HAL_CAPS(PIO)
    pio_ctrl_t pio;
#endif
} pico_board_t;

extern pico_board_t board_inst;


#if HAL_CAPS(PIO)

code_t board_get_pio_inst(board_t *self, inst_num_t pio_inst_num, inst_num_t sm_inst_num, pio_inst_t *out_pio_inst);
code_t board_claim_pio_inst(board_t *self, inst_num_t pio_inst_num, inst_num_t sm_inst_num, pio_inst_t *out_pio_inst);
code_t board_claim_available_pio_inst(board_t *board, pio_inst_t **out_pio_inst);
code_t board_release_pio_inst(board_t *self, pio_inst_t *pio_inst);

#endif