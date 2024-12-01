#include "atmega324p.h"
#include "t3/core/log.h"

#define board_feature(type, n) board->##type##n

void avr_board_init(avr_board_t *board) {
    debug("populating board peropherals");
    
    board->pins[0] = &board->pa0;
    board->pins[1] = &board->pa1;
    board->pins[2] = &board->pa2;
    board->pins[3] = &board->pa3;
    board->pins[4] = &board->pa4;
    board->pins[5] = &board->pa5;
    board->pins[6] = &board->pa6;
    board->pins[7] = &board->pa7;
    board->pins[8] = &board->pb0;
    board->pins[9] = &board->pb1;
    board->pins[10] = &board->pb2;
    board->pins[11] = &board->pb3;
    board->pins[12] = &board->pb4;
    board->pins[13] = &board->pb5;
    board->pins[14] = &board->pb6;
    board->pins[15] = &board->pb7;
    board->pins[16] = &board->pc0;
    board->pins[17] = &board->pc1;
    board->pins[18] = &board->pc2;
    board->pins[19] = &board->pc3;
    board->pins[20] = &board->pc4;
    board->pins[21] = &board->pc5;
    board->pins[22] = &board->pc6;
    board->pins[23] = &board->pc7;
    board->pins[24] = &board->pd0;
    board->pins[25] = &board->pd1;
    board->pins[26] = &board->pd2;
    board->pins[27] = &board->pd3;
    board->pins[28] = &board->pd4;
    board->pins[29] = &board->pd5;
    board->pins[30] = &board->pd6;
    board->pins[31] = &board->pd7;
    
    board->adc[0] = &board->adc0;
    board->adc[1] = &board->adc1;
    board->adc[2] = &board->adc2;
    board->adc[3] = &board->adc3;
    board->adc[4] = &board->adc4;
    board->adc[5] = &board->adc5;
    board->adc[6] = &board->adc6;
    board->adc[7] = &board->adc7;

    board->uart[0] = &board->uart0;
    board->uart[1] = &board->uart1;
}