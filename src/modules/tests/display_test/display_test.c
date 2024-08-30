#include "t3/modules/tests/display_test/module.h"
#include "t3/ic/displays/st7735.h"
#include "t3/ic/displays/ssd1309.h"
#include "t3/ic/displays/ssd1306.h"
#include "t3/ic/displays/ssd1351.h"
#include "t3/io/spi.h"
#include "t3/io/i2c.h"
#include "t3/gui/color.h"
#include "t3/rand.h"
#include "t3/io/dma.h"
#include "t3/gui/fonts/ascii.h"
#include "t3/ic/displays/frame_buf.h"
#include "t3/gui/fonts.h"
#include "t3/gui/fonts/mono_oblique_12pt_7b.h"
#include "t3/gui/fonts/mono_oblique_12pt_sub.h"


// BACKLIGHT
#define DISPLAY_PIN_BLK 28
// RESET
#define DISPLAY_PIN_RST 27
// SPI
#define DISPLAY_SPI_INST 1
#define DISPLAY_PIN_CS 13
#define DISPLAY_PIN_SCK 14
#define DISPLAY_PIN_MOSI 15
#define DISPLAY_PIN_DC 22
// I2C
#define DISPLAY_I2C_INST 1
#define DISPLAY_PIN_SCL 3
#define DISPLAY_PIN_SDA 2

// st7735_t st7735;
// ssd1309_t ssd1309;
// ssd1309_t ssd1306;
// ssd1351_t ssd1351;
display_t display;
spi_t *spi = NULL;
i2c_t *i2c = NULL;
i2c_dev_t ssd1306_i2c;
canvas_t canvas;
frame_buf_t frame_buf;
// font_t *oblique_12pt_font = NULL;
static bool __use_frame_buf = true;
static bool __use_dma = true;
static bool __dma_auto_update = false;

static bool __test_ssd1351 = false;
static bool __test_ssd1306 = false;
static bool __test_st7735 = false;
static bool __test_ssd1309 = true;
static bool __test_backlight = false;


static bool __frame_buf_ready = true;
static uint32_t __frames_drawn = 0;
static frame_t __frames = 0;
time_base_t __elapsed = 0;

static void *__frame_buf_dma_finished(event_t *event, void *sender, void *args, void *state);
static void __test_frame_buf_dma();


static void __init_comm() {
    // TODO: init comm components, messages, etc.
}

static void __init_spi() {
    if (spi == NULL) {
        spi = board_get_spi(sys.board, DISPLAY_SPI_INST);

        spi_activate(spi, 
            board_get_pin(sys.board, DISPLAY_PIN_SCK),
            board_get_pin(sys.board, DISPLAY_PIN_MOSI),
            NULL,
            board_get_pin(sys.board, DISPLAY_PIN_CS));
    }
}

static void __init_i2c() {
    if (i2c == NULL) {
        i2c = board_get_i2c(sys.board, DISPLAY_I2C_INST);
        i2c_activate(i2c,
            board_get_pin(sys.board, DISPLAY_PIN_SCL),
            board_get_pin(sys.board, DISPLAY_PIN_SDA));
    }
}

// 0.96" 80x160 RGB SPI4 waveshare oled
static void __init_st7735() {
    __init_spi();

    io_pin_t *dc = board_get_pin(sys.board, DISPLAY_PIN_DC);
    io_pin_t *rst = board_get_pin(sys.board, DISPLAY_PIN_RST);
    io_pin_t *blk = board_get_pin(sys.board, DISPLAY_PIN_BLK);


    // st7735_spi_init(&st7735, spi, 14, 15, 13);
    // TODO: simply pass in spi_inst or inst_num here instead of making it 2 calls and passing stream
    st7735_spi_init(&display, spi, dc, rst, blk, DISPLAY_ROTATION_90, &((size2_t){.width = 80, .height = 160}));

    // st7735_init(&st7735, 80, 160, 
    //     DISPLAY_ROTATION_90, spi, dc, rst, blk);

    // st7735_set_backlight(&st7735, 1.0);

    display.set_backlight(&display, 1.0);
    // display.set_rotation(&display, DISPLAY_ROTATION_90);
    
    // display = &st7735.base;
}

// 2.42" 128x64 MONO(white) SPI4 waveshare oled
static void __init_ssd1309() {
    __init_spi();
    io_pin_t *dc = board_get_pin(sys.board, DISPLAY_PIN_DC);
    io_pin_t *rst = board_get_pin(sys.board, DISPLAY_PIN_RST);

    display_init_params_t params = {
        .resolution = &(size2_t){.width = 128, .height = 64},
        .bus_params = {
        }
    };

    display_init_spi4(&display, &display_driver_ssd1309, spi, dc, rst, &params);
}

// 0.96" 128x64 MONO(yellow/cyan) I2C waveshare oled
static void __init_ssd1306() {
    __init_i2c();
    i2c_dev_init(&ssd1306_i2c, i2c, 0x3CU, I2C_MODE_SLAVE, I2C_FLAG_NONE);

    display_init_i2c(&display, &display_driver_ssd1306, &ssd1306_i2c, NULL, NULL);
    
    // ssd1309_init(&ssd1306, 128, 64, DISPLAY_BUS_INTERFACE_I2C, &ssd1306_i2c, NULL, NULL);
    // display = &ssd1306.base;
}

// 1.5" 128x128 RGB SPI4 waveshare OLED
static void __init_ssd1351() {
    __init_spi();

    io_pin_t *dc = board_get_pin(sys.board, DISPLAY_PIN_DC);
    io_pin_t *rst = board_get_pin(sys.board, DISPLAY_PIN_RST);
    display_init_spi4(&display, &display_driver_ssd1351, spi, dc, rst, NULL);
}

code_t display_test_init() {
    // TODO: initialize any components, allocate any memory etc. that the module will need to run
    code_t result = CODE_SUCCESS;
    
    __init_comm();

    if (__test_ssd1351) {
        __init_ssd1351();
    } else if (__test_ssd1306) {
        __init_ssd1306();
    } else if (__test_st7735) {
        __init_st7735();
    } else if (__test_ssd1309) {
        __init_ssd1309();
    }

    canvas_init(&canvas, &display.surface);
    canvas_set_text_wrap(&canvas, TEXT_WRAP_CHAR);

    if (__use_frame_buf) {
        display.create_frame_buf(&frame_buf, &display);
        canvas_set_surface(&canvas, &frame_buf.surface);
        
        if (__use_dma) {
            frame_buf_create_dma(&frame_buf, __dma_auto_update);
            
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
        code_t result = frame_buf_write_to_display(&frame_buf, &display);
        // result = dma_ch_await(frame_buf_dma, time_convert(10, TIME_PREC_S, TIME_PREC_TICKS));

        // if (result != CODE_SUCCESS) {
        //     error(result, "frame buf dma await failed");
        // }
    }

    if (!__use_dma) {
        __frames_drawn++;
    }
}

static void __test_fill_color() {
    canvas_fill(&canvas, color16(rand16()));

    __frame_buf_write();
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
    canvas_fill(&canvas, color16(0x0000));

    // pt1_t x = rand_range(0, 100);
    // pt1_t y = rand_range(0, 100);
    dim_t w = rand_range(2, 30);
    dim_t h = rand_range(2, 30);
    // color_t c = color16(rand16());

    dim_t sw = rect_width(&canvas.surface->rect);
    pt1_t mx = sw / 2;
    dim_t sh = rect_height(&canvas.surface->rect);
    pt1_t my = sh / 2;
    
    // rect red - top left moving right
    w = 20;
    h = 12;
    canvas_fill_rect(&canvas, 
        0 + iupdate, 
        0, 
        w, h, rgb16(255, 0, 0));

    // rect blue - top right moving down/left
    w = 10;
    h = 30;
    canvas_fill_rect(&canvas, 
        sw - w - iupdate, 
        0 + iupdate, 
        w, h, rgb16(0, 255, 0));

    // circle - bottom left moving right
    dim_t r = 10;
    canvas_fill_circle(&canvas, 
        0 + (r / 2) + iupdate, 
        sh - (r / 2), 
        r, rgb16(0, 255, 0));
    
    // triangle - center moving left
    w = 20;
    h = 40;
    canvas_fill_triangle(&canvas, 
        mx - iupdate, my - (h / 2), 
        mx - (w / 2) - iupdate, my + (h / 2), 
        mx + (w / 2) - iupdate, my + (h / 2), 
        rgb16(255, 0, 255));
    canvas_draw_triangle(&canvas, 
        mx, my - (h / 2), 
        mx - (w / 2), my + (h / 2), 
        mx + (w / 2), my + (h / 2), 
        rgb16(255, 0, 255));

    // round_rect - bottom right moving up/left
    // canvas_fill_round_rect(&canvas, sw - 40 - iupdate,   
    //     sh - 40 - iupdate, 
    //     40, 40, 8, rgb16(0, 255, 255));

    canvas_draw_rect(&canvas, sw - 40 - iupdate,   
        sh - 40 - iupdate, 
        40, 40, rgb16(255, 0, 0));

    if (iupdate > rect_height(&canvas.surface->rect)) {
        iupdate = 0;
    }

    iupdate++;
    __frame_buf_write();
}

static void __test_rotation() {
    if (!display.can_rotate(&display)) {
        error(CODE_UNSUPPORTED, "display driver %s does not support rotation", debug_name_get(display.driver));
        return;
    }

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
        display.set_rotation(&display, r);
        // st7735_set_rotation(&st7735, r);
        
        for (int y = 0; y < rect_height(&display.surface.rect); y++) {
            for (int x = 0; x < rect_width(&display.surface.rect); x++) {
                canvas_draw_px(&canvas, x, y, color);
                sleep_us(100);
            }
        }
    }
    
    __frame_buf_write();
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

static void __run_tests() {
    // __test_fill_color();
    __test_shapes();
}


code_t display_test_update() {
    __elapsed += sys.clk.elapsed;
    __frames++;

    if (__elapsed >= 1) {
        debug("fps: %f", (float)__frames / __elapsed);
        debug("dps: %f", (float)__frames_drawn / __elapsed);
        __elapsed -= 1.0;
        __frames = 0;
        __frames_drawn = 0;
    }
    
    if (__use_frame_buf && __use_dma) {
        if (__frame_buf_ready || __dma_auto_update) {
            // if (__frames_drawn > 0 && __frames_drawn % 10 == 0) {
            //     debug("%u frames drawn! wooooo!!", __frames_drawn);
            // }
            __run_tests();
        }
    } else {
        // if (last_update == 0 || sys.clk.ticks - last_update > time_convert(ms_update, TIME_PREC_MS, TIME_PREC_TICKS)) {
            // __test_fill_color();
            // __test_shapes();
            // __test_rotation();
            
            // last_update = sys.clk.ticks;
            // iupdate++;
        // }
        __run_tests();
    }

    // iupdate++;


    if (__test_st7735 && __test_backlight) {
        backlight += backlight_dir;

        if (backlight <= 0) {
            backlight = 0;
            backlight_dir *= -1;
        } else if (backlight >= 1) {
            backlight = 1;
            backlight_dir *= -1;
        }

        // st7735_set_backlight(&st7735, backlight);
    }


    
    return CODE_SUCCESS;
}

code_t display_test_stop() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}