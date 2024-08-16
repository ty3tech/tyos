#include "t3/modules/display_test/module.h"
#include "t3/ic/displays/st7735.h"
#include "t3/io/spi.h"
#include "t3/gui/color.h"
#include "t3/rand.h"


st7735_t st7735;
canvas_t canvas;


static void __init_comm() {
    // TODO: init comm components, messages, etc.
}


code_t display_test_init() {
    // TODO: initialize any components, allocate any memory etc. that the module will need to run
    __init_comm();

    spi_t *spi = board_get_spi(sys.board, 1);
    // io_pin_t *sck = board_get_pin(sys.board, 14);
    // io_pin_t *sda = board_get_pin(sys.board, 15);
    io_pin_t *cs = board_get_pin(sys.board, 13);
    io_pin_t *dcx = board_get_pin(sys.board, 12);
    io_pin_t *rst = board_get_pin(sys.board, 27);
    io_pin_t *blk = board_get_pin(sys.board, 28);

    st7735_spi_init(spi, 14, 15);
    // spi_activate(spi, sck, sda, sda, NULL);
    st7735_init(&st7735, ST7735_PCB_BLACK, 160, 80, 
        st7735_madctl_from_reg(0xa8), &spi->stream, dcx, cs, rst, blk);
    canvas_init(&canvas, &st7735.base.surface);
    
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
    canvas_fill(&canvas, color16(0xffff));
    
    return CODE_SUCCESS;
}

float backlight = 1.0;
float backlight_dir = -0.1;
ticks_t last_update = 0;
bool last_color = false;

code_t display_test_update() {
    // TODO: called every frame while the module is still running
    if (sys.clk.ticks - last_update > time_convert(1, TIME_PREC_S, TIME_PREC_TICKS)) {
        
        // st7735_reset(&st7735);
        // sleep_ms(10);
        canvas_fill(&canvas, color16(rand16()));
        last_color = !last_color;
        last_update = sys.clk.ticks;
    }

    backlight += backlight_dir;

    if (backlight <= 0) {
        backlight = 0;
        backlight_dir *= -1;
    } else if (backlight >= 1) {
        backlight = 1;
        backlight_dir *= -1;
    }

    st7735_set_backlight(&st7735, backlight);
    
    return CODE_SUCCESS;
}

code_t display_test_stop() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}