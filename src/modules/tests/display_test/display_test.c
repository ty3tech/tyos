#include "t3/modules/display_test/module.h"
#include "t3/ic/displays/st7735.h"
#include "t3/io/spi.h"


st7735_t st7735;



static void __init_comm() {
    // TODO: init comm components, messages, etc.
}


code_t display_test_init() {
    // TODO: initialize any components, allocate any memory etc. that the module will need to run
    __init_comm();

    // spi_t *spi = board_get_spi(sys.board, 0);
    // st7735_init(&st7735, ST7735_PCB_GENERIC, 80, 160, &spi->stream, )
    
    return CODE_SUCCESS;
}

code_t display_test_get_streams(stream_t **send, stream_t **recv) {
    // TODO: assign comm components to the provided stream refs
    send = NULL;
    recv = NULL;
    
    return CODE_SUCCESS;
}

code_t display_test_start() {
    // TODO: called on first frame when the module should start functioning
    return CODE_SUCCESS;
}

code_t display_test_update() {
    // TODO: called every frame while the module is still running
    return CODE_SUCCESS;
}

code_t display_test_stop() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}