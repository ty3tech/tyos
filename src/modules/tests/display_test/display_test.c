#include "t3/modules/display_test/module.h"
#include "t3/ic/displays/st7735.h"
#include "t3/ic/displays/ssd1309.h"
#include "t3/io/spi.h"
#include "t3/gui/color.h"
#include "t3/rand.h"
#include "t3/io/dma.h"
#include "t3/gui/fonts/ascii.h"
#include "t3/ic/displays/frame_buf.h"
#include "t3/gui/fonts.h"
#include "t3/gui/fonts/mono_oblique_12pt_7b.h"
#include "t3/gui/fonts/mono_oblique_12pt_sub.h"


st7735_t st7735;
ssd1309_t ssd1309;
display_t *display = NULL;
spi_t *spi = NULL;
canvas_t canvas;
frame_buf_t frame_buf;
// font_t *oblique_12pt_font = NULL;
static bool __use_frame_buf = false;
static bool __use_dma = true;
static bool __dma_auto_update = false;

static void *__frame_buf_dma_finished(event_t *event, void *sender, void *args, void *state);
static void __test_frame_buf_dma();


static void __init_comm() {
    // TODO: init comm components, messages, etc.
}

static void __init_st7735() {
    spi = board_get_spi(sys.board, 1);
    io_pin_t *dc = board_get_pin(sys.board, 12);
    io_pin_t *rst = board_get_pin(sys.board, 27);
    io_pin_t *blk = board_get_pin(sys.board, 28);

    spi_activate(spi, 
        board_get_pin(sys.board, 15),
        board_get_pin(sys.board, 14),
        NULL,
        board_get_pin(sys.board, 13));

    // st7735_spi_init(&st7735, spi, 14, 15, 13);
    // TODO: simply pass in spi_inst or inst_num here instead of making it 2 calls and passing stream
    st7735_init(&st7735, 80, 160, 
        DISPLAY_ROTATION_90, spi, dc, rst, blk);

    st7735_set_backlight(&st7735, 1.0);
    
    display = &st7735.base;
}

static void __init_ssd1309() {
    spi = board_get_spi(sys.board, 1);
    io_pin_t *dc = board_get_pin(sys.board, 12);
    io_pin_t *rst = board_get_pin(sys.board, 27);

    spi_activate(spi, 
        board_get_pin(sys.board, 15),
        board_get_pin(sys.board, 14),
        NULL,
        board_get_pin(sys.board, 13));

    ssd1309_init(&ssd1309, 128, 64, DISPLAY_BUS_INTERFACE_SPI4, spi, dc, rst);
    display = &ssd1309.base;
}

code_t display_test_init() {
    // TODO: initialize any components, allocate any memory etc. that the module will need to run
    code_t result = CODE_SUCCESS;
    
    __init_comm();

    __init_st7735();
    // __init_ssd1309();

    canvas_init(&canvas, &display->surface);
    canvas_set_text_wrap(&canvas, TEXT_WRAP_CHAR);

    if (__use_frame_buf) {
        display->create_frame_buf(&frame_buf, display);
        // frame_buf_init(&frame_buf, display->width, display->height, display->surface.color_mode, display->rotation);
        
        if (__use_dma) {
            frame_buf_create_dma(&frame_buf, __dma_auto_update);
            
            // result = board_claim_available_dma_ch(sys.board, &frame_buf_dma);
            // dma_ch_init(frame_buf_dma, DMA_PERIPH_RAM, frame_buf.writer.data->buf, 
            //     DMA_PERIPH_SPI, &spi->inst_num, DMA_WORD_SIZE_16, frame_buf.writer.data->size, NULL);
            // frame_buf_set_dma(&frame_buf, frame_buf_dma, __dma_auto_update);

            if (!__dma_auto_update) {
                dma_ch_irq_set_enabled(frame_buf.dma, true);
                event_manager_subscribe(&frame_buf.dma->irq->events, &IRQ_EVENT_TRIGGERED, __frame_buf_dma_finished, NULL);
            }
        }
    }

    return result;
}

code_t display_test_get_streams(stream_t **send, stream_t **recv) {
    // TODO: assign comm components to the provided stream refs
    send = NULL;
    recv = NULL;
    
    return CODE_SUCCESS;
}

code_t display_test_start() {
    // TODO: called on first frame when the module should start functioning
    canvas_set_font(&canvas, &ascii_font);

    if (__use_frame_buf) {
        canvas_set_surface(&canvas, &frame_buf.surface);
    }

    // canvas_fill(&canvas, color16(0xffff));
    
    // __test_frame_buf_dma();
    
    return CODE_SUCCESS;
}

static bool __frame_buf_ready = true;
static uint32_t __frames_drawn = 0;
uint16_t ms_update = 0;
float backlight = 1.0;
float backlight_dir = -0.1;
ticks_t last_update = 0;
uint16_t iupdate = 0;
uint8_t iword = 0;
char *words[4] = {
    "hello word",
    "testing stuff",
    "and now for something completely different",
    "fin"
};

static void __frame_buf_write() {
    if (__use_frame_buf && !__dma_auto_update) {
        __frame_buf_ready = false;
        code_t result = frame_buf_write_to_display(&frame_buf, display);
        // result = dma_ch_await(frame_buf_dma, time_convert(10, TIME_PREC_S, TIME_PREC_TICKS));

        // if (result != CODE_SUCCESS) {
        //     error(result, "frame buf dma await failed");
        // }
    }
}

static void __test_fill_color() {
    canvas_fill(&canvas, color16(rand16()));
}

static void __test_text() {
    char *word = words[iword++];
    if (iword >= 4) {
        iword = 0;
    }
    
    canvas_fill(&canvas, color16(0xffff));

    canvas_set_font(&canvas, &ascii_font);
    canvas_draw_text(&canvas, 10, 10, word, color16(0x0000), color16(0xffff), 1);

    canvas_set_font(&canvas, &mono_oblique_12pt_7b_font);
    canvas_draw_text(&canvas, 10, 40, word, color16(0x0000), color16(0xffff), 1);

    // canvas_set_font(&canvas, &mono_oblique_12pt_sub_font);
    // canvas_draw_text(&canvas, 10, 30, "01234.56789", color16(0x0000), color16(0xffff), 1);

    // st7735.base.draw_frame(&st7735.base, &frame_buf);


    __frame_buf_write();
}


static void __test_shapes() {
    canvas_fill(&canvas, color16(0xffff));

    // pt1_t x = rand_range(0, 100);
    // pt1_t y = rand_range(0, 100);
    // dim_t w = rand_range(2, 30);
    // dim_t h = rand_range(2, 30);
    // color_t c = color16(rand16());

    
    canvas_fill_rect(&canvas, 30, 10 + iupdate, 20, 12, rgb16(255, 0, 0));
    canvas_fill_rect(&canvas, 0, 40 + iupdate, 10, 30, rgb16(0, 0, 255));

    canvas_fill_circle(&canvas, rect_height(&canvas.surface->rect) - iupdate, 40, 10, rgb16(0, 255, 0));
    
    canvas_fill_triangle(&canvas, 50 - iupdate, 0, 40 - iupdate, 60, 70 - iupdate, 20, rgb16(255, 0, 255));
    canvas_draw_triangle(&canvas, 50, 0, 40, 60, 70, 20, rgb16(80, 0, 80));

    canvas_fill_round_rect(&canvas, 100 - iupdate, 10 + iupdate, 50, 50, 8, rgb16(0, 255, 255));

    if (iupdate > rect_height(&canvas.surface->rect)) {
        iupdate = 0;
    }

    iupdate++;
    __frame_buf_write();
}

static void __test_rotation() {
    canvas_fill(&canvas, color16(0xffff));

    color_t colors[4] = {
        rgb16(255, 0, 0), // red
        rgb16(0, 255, 0), // green
        rgb16(0, 0, 255), // blue
        rgb16(255, 0, 255) // purple?
    };
    int r = 0;
    color_t color;

    for (int r = 0; r < 4; r++) {
        debug("rotation %d", r);
        color = colors[r];
        st7735_set_rotation(&st7735, r);
        
        for (int y = 0; y < rect_height(&display->surface.rect); y++) {
            for (int x = 0; x < rect_width(&display->surface.rect); x++) {
                canvas_draw_px(&canvas, x, y, color);
                sleep_us(100);
            }
        }
    }
}

static void *__frame_buf_dma_finished(event_t *event, void *sender, void *args, void *state) {
    __frames_drawn++;

    // if (__frames_drawn % 10 == 0) {
    //     debug("%u frames drawn! wooooo!!", __frames_drawn);
    // }
    
    __frame_buf_ready = true;
    // __test_text();
    // dma_ch_start(frame_buf_dma);
}

static void __test_frame_buf() {
    canvas_set_surface(&canvas, &frame_buf.surface);
}

static void __test_frame_buf_dma() {
    __test_frame_buf();
    __test_text();
}

code_t display_test_update() {
    if (__use_frame_buf && __use_dma) {
        if (__frame_buf_ready || __dma_auto_update) {
            if (__frames_drawn > 0 && __frames_drawn % 10 == 0) {
                debug("%u frames drawn! wooooo!!", __frames_drawn);
            }


            __test_shapes();
        }
    } else {
        if (last_update == 0 || sys.clk.ticks - last_update > time_convert(ms_update, TIME_PREC_MS, TIME_PREC_TICKS)) {
            // __test_fill_color();
            __test_shapes();
            // __test_rotation();
            
            last_update = sys.clk.ticks;
            iupdate++;
        }
    }

    backlight += backlight_dir;

    if (backlight <= 0) {
        backlight = 0;
        backlight_dir *= -1;
    } else if (backlight >= 1) {
        backlight = 1;
        backlight_dir *= -1;
    }

    // st7735_set_backlight(&st7735, backlight);


    
    return CODE_SUCCESS;
}

code_t display_test_stop() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}