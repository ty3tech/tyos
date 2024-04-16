#include "t3/hal/core.h"
#include "t3/io/board.h"
#include "t3/time.h"
#include "t3/io/pins.h"
#include "t3/stm/board.h"


// static io_pin_t pb12;
// static stm_board_t board;
static board_t *board;

int main(void) {
// #ifdef SEMIHOSTING
//   	initialise_monitor_handles();
// #endif
    
    hal_sys_init();

    board = board_create();
    io_pin_t *pa0 = hal_board_get_pin(board, 0);
    io_pin_t *pb12 = hal_board_get_pin(board, 28);

    uart_t *uart = hal_board_get_uart(board, 0);
    
    printf("uart initialized!");
    // io_pin_init(&pb12, NULL, 27, true);
    bool is_on = false;

    while (1)
    {
        sleep(100, TIME_PREC_MS);

        // io_pin_set_value(pb12, is_on);
        io_pin_set_value(pb12, is_on);
        io_pin_set_value(pa0, is_on);

        is_on = !is_on;

        printf("is_on=%i", is_on);
    }
}

