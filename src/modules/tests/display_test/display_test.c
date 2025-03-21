#include "t3/modules/tests/display_test/module.h"
#include "t3/ic/displays/st7735.h"
#include "t3/ic/displays/st7789v2.h"
#include "t3/ic/displays/ssd1309.h"
#include "t3/ic/displays/ssd1306.h"
#include "t3/ic/displays/ssd1351.h"
#include "t3/io/spi.h"
#include "t3/io/i2c.h"
#include "t3/rand.h"
#include "t3/io/dma.h"
#include "t3/ic/displays/frame_buf.h"
#include "t3/gui/canvas.h"
#include "t3/gui/color.h"
#include "t3/gui/fonts.h"
#include "t3/gui/fonts/ascii.h"
#include "t3/gui/fonts/mono_oblique_12pt_7b.h"
#include "t3/gui/fonts/mono_oblique_12pt_sub.h"
#include "t3/io/controls.h"


#if HAL_CAPS(PIO) && __RP2__
#include "t3/rp2/display.h"
#endif


// BACKLIGHT
#define DISPLAY0_PIN_BLK 15
// RESET
#define DISPLAY0_PIN_RST 9
// SPI
#define DISPLAY0_SPI_INST 1
#define DISPLAY0_PIN_CS 13
#define DISPLAY0_PIN_SCK 10
#define DISPLAY0_PIN_MOSI 11
#define DISPLAY0_PIN_DC 12
// I2C
#define DISPLAY0_I2C_INST 0
#define DISPLAY0_PIN_SDA 4
#define DISPLAY0_PIN_SCL 5


// BACKLIGHT
#define DISPLAY1_PIN_BLK 15
// RESET
#define DISPLAY1_PIN_RST 9
// SPI
#define DISPLAY1_SPI_INST 0
#define DISPLAY1_PIN_CS 13
#define DISPLAY1_PIN_SCK 14
#define DISPLAY1_PIN_MOSI 15
#define DISPLAY1_PIN_DC 22
// I2C
#define DISPLAY1_I2C_INST 1
#define DISPLAY1_PIN_SDA 2
#define DISPLAY1_PIN_SCL 3


// BACKLIGHT
#define DISPLAY_PIN_BLK(n) (n ? DISPLAY1_PIN_BLK : DISPLAY0_PIN_BLK)
// RESET
#define DISPLAY_PIN_RST(n) (n ? DISPLAY1_PIN_RST : DISPLAY0_PIN_RST)
// SPI
#define DISPLAY_SPI_INST(n) (n ? DISPLAY1_SPI_INST : DISPLAY0_SPI_INST)
#define DISPLAY_PIN_CS(n) (n ? DISPLAY1_PIN_CS : DISPLAY0_PIN_CS)
#define DISPLAY_PIN_SCK(n) (n ? DISPLAY1_PIN_SCK : DISPLAY0_PIN_SCK)
#define DISPLAY_PIN_MOSI(n) (n ? DISPLAY1_PIN_MOSI : DISPLAY0_PIN_MOSI)
#define DISPLAY_PIN_DC(n) (n ? DISPLAY1_PIN_DC : DISPLAY0_PIN_DC)
// I2C
#define DISPLAY_I2C_INST(n) (n ? DISPLAY1_I2C_INST : DISPLAY0_I2C_INST)
#define DISPLAY_PIN_SDA(n) (n ? DISPLAY1_PIN_SDA : DISPLAY0_PIN_SDA)
#define DISPLAY_PIN_SCL(n) (n ? DISPLAY1_PIN_SCL : DISPLAY0_PIN_SCL)



// TODO: turn some of this script into a "display_selector" module or template
// any module that uses displays is likely to copy a lot of this logic




float fps;
float dps;
len_t dpf;
frame_t frame_count;
float elapsed_total;

static frame_t __frame_elapsed = 0;
static uint32_t __frames_drawn = 0;
time_base_t elapsed_frame = 0;
time_base_t __test_elapsed = 0;


// st7735_t st7735;
// ssd1309_t ssd1309;
// ssd1309_t ssd1306;
// ssd1351_t ssd1351;
// TODO: display should be an array to support multi-display tests
display_t display;
st7789v2_t *st7789v2 = NULL;
spi_bus_t *spi = NULL;
spi_slave_t spi_slave[2];
spi_device_t spi_device[2];
btn_ctrl_t btn1;
i2c_t *i2c = NULL;
i2c_dev_t ssd1306_i2c;
canvas_t canvas;
frame_buf_t frame_buf;
// font_t *oblique_12pt_font = NULL;
static bool __use_frame_buf = true;
static bool __use_dma = true;
static bool __dma_auto_update = true;
color_t __fill_color;
display_bus_custom_interface_t *custom_display_interface = NULL;

static bool __test_ssd1351 = false;
static bool __test_ssd1306 = false;
static bool __test_ssd1309 = false;
static bool __test_st7735 = false;
static bool __test_st7789v2 = true;
static bool __test_gui = false;
static bool __test_fonts = true;
static bool __test_btn1 = true;
#if HAL_CAPS(PIO) && __RP2__
static bool __test_pio = CFG_MOD_TEST_PIO;
rp2_pio_display_bus_interface_spi4_t pio_display_interface;
#endif

static bool __frame_buf_ready = true;


static void __frame_buf_dma_finished(event_t *event, void *sender, void *args, void *state);
static void __test_frame_buf_dma();
static void __next_frame(event_t *event, void *sender, void *args, void *state);


static void __init_comm() {
    // TODO: init comm components, messages, etc.
}

static void __init_spi(uint8_t disp_num) {
    if (spi == NULL) {
        spi = board_get_spi(sys.board, DISPLAY_SPI_INST(disp_num));

        io_pin_t *sck = NULL;
        io_pin_t *mosi = NULL;

        // if (!__test_pio) {
            sck = board_get_pin(sys.board, DISPLAY_PIN_SCK(disp_num), PIN_NUM_SCHEME_GPIO);
            mosi = board_get_pin(sys.board, DISPLAY_PIN_MOSI(disp_num), PIN_NUM_SCHEME_GPIO);
        // }

        spi_bus_activate_master_mode(spi, sck, mosi, NULL);
        spi_slave_init(&spi_slave[disp_num], spi, board_get_pin(sys.board, DISPLAY_PIN_CS(disp_num), PIN_NUM_SCHEME_GPIO), 
            &spi_device[disp_num], "display_spi_slave", NULL);
    }
}

static void __init_i2c(uint8_t disp_num) {
    if (i2c == NULL) {
        i2c = board_get_i2c(sys.board, DISPLAY_I2C_INST(disp_num));
        i2c_activate(i2c,
            board_get_pin(sys.board, DISPLAY_PIN_SCL(disp_num), PIN_NUM_SCHEME_GPIO),
            board_get_pin(sys.board, DISPLAY_PIN_SDA(disp_num), PIN_NUM_SCHEME_GPIO));
    }
}

static code_t __init_pio(uint8_t disp_num) {
    try_fail(rp2_pio_display_bus_interface_spi4(&pio_display_interface,
        board_get_pin(sys.board, DISPLAY_PIN_SCK(disp_num), PIN_NUM_SCHEME_GPIO),
        board_get_pin(sys.board, DISPLAY_PIN_MOSI(disp_num), PIN_NUM_SCHEME_GPIO), 
        1.0F));
    custom_display_interface = &pio_display_interface.display_interface;
}

// 0.96" 80x160 RGB SPI4 waveshare oled
static void __init_st7735(uint8_t disp_num) {
    __init_spi(disp_num);

    io_pin_t *dc = board_get_pin(sys.board, DISPLAY_PIN_DC(disp_num), PIN_NUM_SCHEME_GPIO);
    io_pin_t *rst = board_get_pin(sys.board, DISPLAY_PIN_RST(disp_num), PIN_NUM_SCHEME_GPIO);
    io_pin_t *blk = board_get_pin(sys.board, DISPLAY_PIN_BLK(disp_num), PIN_NUM_SCHEME_GPIO);


    // st7735_spi_init(&st7735, spi, 14, 15, 13);
    // TODO: simply pass in spi_inst or inst_num here instead of making it 2 calls and passing stream
    st7735_spi_init(&display, &spi_slave[disp_num], dc, rst, blk, DISPLAY_ROTATION_90, &((size2_t){.width = 80, .height = 160}));

    // st7735_init(&st7735, 80, 160, 
    //     DISPLAY1_ROTATION_90, spi, dc, rst, blk);

    // st7735_set_backlight(&st7735, 1.0);

    display.set_backlight(&display, 1.0);
    // display.set_rotation(&display, DISPLAY1_ROTATION_90);
    
    // display = &st7735.base;

}

static void __init_st7789v2(uint8_t disp_num) {
    io_pin_t *dc = board_get_pin(sys.board, DISPLAY_PIN_DC(disp_num), PIN_NUM_SCHEME_GPIO);
    io_pin_t *rst = board_get_pin(sys.board, DISPLAY_PIN_RST(disp_num), PIN_NUM_SCHEME_GPIO);
    io_pin_t *blk = board_get_pin(sys.board, DISPLAY_PIN_BLK(disp_num), PIN_NUM_SCHEME_GPIO);

    if (__test_pio) {
        io_pin_t *cs = board_get_pin(sys.board, DISPLAY_PIN_CS(disp_num), PIN_NUM_SCHEME_GPIO);

        __init_pio(disp_num);
        display_config_t config = DISPLAY_CONFIG();
        config.rotation = DISPLAY_ROTATION_270;
        config.resolution = &(size2_t){.width = 170, .height = 320};
        config.bus_params.interface = DISPLAY_BUS_INTERFACE_SPI4;
        config.bus_params.custom_interface = custom_display_interface;
        config.bus_params.pins = (io_pin_t*[DBUS_PINS_SPI4_COUNT]){0};
        config.bus_params.pins[DBUS_PINS_SPI4_DC] = dc;
        config.bus_params.pins[DBUS_PINS_SPI4_RST] = rst;
        config.bus_params.pins[DBUS_PINS_SPI4_CS] = cs;
        st7789v2 = st7789v2_create(&display, dc, rst, blk, &config);
    } else {
        __init_spi(disp_num);
        st7789v2_spi_init(&display, &spi_slave[disp_num], dc, rst, blk, 
            &DISPLAY_CONFIG(.rotation = DISPLAY_ROTATION_270, .resolution = &(size2_t){.width = 170, .height = 320}));
    }
    
    display.set_backlight(&display, 1.0);
}

// 2.42" 128x64 MONO(white) SPI4 waveshare oled
static void __init_ssd1309(uint8_t disp_num) {
    __init_spi(disp_num);
    io_pin_t *dc = board_get_pin(sys.board, DISPLAY_PIN_DC(disp_num), PIN_NUM_SCHEME_GPIO);
    io_pin_t *rst = board_get_pin(sys.board, DISPLAY_PIN_RST(disp_num), PIN_NUM_SCHEME_GPIO);

    display_config_t params = DISPLAY_CONFIG(.resolution = &(size2_t){.width = 128, .height = 64});

    display_init_spi4(&display, &display_driver_ssd1309, &spi_slave[disp_num], dc, rst, &params);
}

// 0.96" 128x64 MONO(yellow/cyan) I2C waveshare oled
static void __init_ssd1306(uint8_t disp_num) {
    __init_i2c(disp_num);
    i2c_dev_init(&ssd1306_i2c, i2c, 0x3CU, I2C_MODE_SLAVE, I2C_FLAG_NONE);

    display_init_i2c(&display, &display_driver_ssd1306, &ssd1306_i2c, NULL, NULL);
}

// 1.5" 128x128 RGB SPI4 waveshare OLED
static void __init_ssd1351(uint8_t disp_num) {
    __init_spi(disp_num);

    // display_config_t params = {
    //     .resolution = &(size2_t){.width = 128, .height = 128},
    //     .bus_params = {
    //         .
    //     }
    // };

    io_pin_t *dc = board_get_pin(sys.board, DISPLAY_PIN_DC(disp_num), PIN_NUM_SCHEME_GPIO);
    io_pin_t *rst = board_get_pin(sys.board, DISPLAY_PIN_RST(disp_num), PIN_NUM_SCHEME_GPIO);
    display_init_spi4(&display, &display_driver_ssd1351, &spi_slave[disp_num], dc, rst, NULL);
}

static void __test_btn1_pressed(event_t *event, void *sender, void *args, void *state) {
    display_reinit(&display, NULL);
}

code_t display_test_init() {
    // TODO: initialize any components, allocate any memory etc. that the module will need to run
    code_t result = CODE_SUCCESS;
    uint8_t disp_num = 0; 

    sleep_ms(250); // to allow vregs to stabilize?
    
    __init_comm();

    mod.theme = GUI_COLOR_THEME_DEFAULT();
    
#if GUI_MODE_DEFAULT == GUI_MODE_IMMEDIATE
    nuklear_init(&mod.nuke, &canvas);
    mod.iface = &mod.nuke.base.base;
#elif GUI_MODE_DEFAULT == GUI_MODE_RETAINED
    mod.iface = &mod.elements.base.base;
#endif

    gui_engine_init(&mod.gui, mod.iface, &canvas, NULL);

    ctrl_mgr_init(sys.board, NULL);

    if (__test_btn1) {
        btn_init(&btn1, board_claim_pin(sys.board, 8, PIN_NUM_SCHEME_GPIO), &BTN_CTRL_CONFIG(.active_high = {true, true}, .debounce = { .prec = TIME_PREC_MS, .base = 50 }));
        event_subscribe(&btn1.on_pressed, __test_btn1_pressed, &btn1);
    }

    if (__test_ssd1351) {
        __init_ssd1351(disp_num++);
    } else if (__test_ssd1306) {
        __init_ssd1306(disp_num++);
    } else if (__test_st7735) {
        __init_st7735(disp_num++);
    } else if (__test_st7789v2) {
        __init_st7789v2(disp_num++);
    } else if (__test_ssd1309) {
        __init_ssd1309(disp_num++);
    }

    if (color_mode_bitdepth(display.surface.color_mode) == 1) {
        __fill_color = COLOR16(0x0000);
    } else {
        __fill_color = COLOR16(0xffff);
    }

    canvas_init(&canvas, &display.surface, &ascii_font);
    canvas_set_text_wrap(&canvas, TEXT_WRAP_CHAR);

    if (__use_frame_buf) {
        frame_buf_config_t fb_config = FRAME_BUF_CONFIG();
        fb_config.use_dma = __use_dma;
        fb_config.auto_update_dma = __dma_auto_update;
        fb_config.display = &display;

        display.init_frame_buf(&display, &frame_buf, &fb_config);
        canvas_set_surface(&canvas, &frame_buf.surface);
        
        if (__use_dma) {
            validates(frame_buf.dma != NULL, "frame_buf dma not initialized");
            // frame_buf_create_dma(&frame_buf, __dma_auto_update);
            event_subscribe(&frame_buf.dma->on_finished, __frame_buf_dma_finished, &frame_buf);
            
            if (__dma_auto_update) {
                // dma_ch_irq_set_enabled(frame_buf.dma, true);
                // event_manager_subscribe(&frame_buf.dma->irq->events, &IRQ_EVENT_TRIGGERED, __frame_buf_dma_finished, NULL);
                event_subscribe(&frame_buf.write_complete, __next_frame, &frame_buf);
            }
        }
    }

    if (__test_gui) {
        gui_test_init();
    } else if (__test_fonts) {
        font_test_init();
    }

    return result;
}

code_t display_test_start() {
    // TODO: called on first frame when the module should start functioning

    if (__use_frame_buf) {
        canvas_set_surface(&canvas, &frame_buf.surface);
    }

    if (__use_dma && __dma_auto_update) {
        // kick off the first update
        frame_buf_write_to_display(&frame_buf, &display);
    }

    return CODE_SUCCESS;
}

code_t display_test_get_streams(stream_t **send, stream_t **recv) {
    // TODO: assign comm components to the provided stream refs
    send = NULL;
    recv = NULL;
    
    return CODE_SUCCESS;
}

static void __frame_buf_write() {
    if (__use_frame_buf && (!__use_dma || (__use_dma && !__dma_auto_update))) {
        __frame_buf_ready = false;
        code_t result = frame_buf_write_to_display(&frame_buf, &display);
    }

    if (!__use_dma) {
        __frames_drawn++;
    }
}

static void __test_fill() {
    canvas_fill(&canvas, color16(rand16()));
}

float backlight = 1.0;
float backlight_dir = -0.1;
uint16_t iupdate = 0;
uint8_t iword = 0;
char *words[4] = {
    "hello word",
    "testing stuff",
    "and now for something completely different",
    "fin"
};

static void __test_text() {
    if (__test_elapsed > 2.0) {
        iword++;
        if (iword >= 4) {
            iword = 0;
        }
        __test_elapsed = 0;
    }

    char *word = words[iword];
    
    canvas_fill(&canvas, __fill_color);
    canvas_draw_text(&canvas, 10, 10, word, GRAYSCALE(255), NULL, &ascii_font, 1, NULL);
    canvas_draw_text(&canvas, 10, 40, word, GRAYSCALE(255), NULL, &mono_oblique_12pt_7b_font, 1, NULL);
}

static uint16_t __ishapes;

static void __test_shapes() {
    canvas_fill(&canvas, COLOR16(0x0000));

    // pt1_t x = rand_range(0, 100);
    // pt1_t y = rand_range(0, 100);
    dim_t w = rand_range(2, 30);
    dim_t h = rand_range(2, 30);
    // color_t c = color16(rand16());

    dim_t sw = rect2_width(&canvas.surface->rect);
    pt1_t mx = sw / 2;
    dim_t sh = rect2_height(&canvas.surface->rect);
    pt1_t my = sh / 2;
    
    // rect red - top left moving right
    w = 20;
    h = 12;
    canvas_fill_rect(&canvas, 
        0 + __ishapes, 
        0, 
        w, h, RGB(255, 0, 0));

    // rect blue - top right moving down/left
    w = 10;
    h = 30;
    canvas_fill_rect(&canvas, 
        sw - w - __ishapes, 
        0 + __ishapes, 
        w, h, RGB(0, 255, 0));

    // circle - bottom left moving right
    dim_t r = 10;
    canvas_fill_circle(&canvas, 
        0 + (r / 2) + __ishapes, 
        sh - (r / 2), 
        r, RGB(0, 255, 0));
    
    // triangle - center moving left
    w = 20;
    h = 40;
    canvas_fill_triangle(&canvas, 
        mx - __ishapes, my - (h / 2), 
        mx - (w / 2) - __ishapes, my + (h / 2), 
        mx + (w / 2) - __ishapes, my + (h / 2), 
        RGB(255, 0, 255));
    canvas_draw_triangle(&canvas, 
        mx, my - (h / 2), 
        mx - (w / 2), my + (h / 2), 
        mx + (w / 2), my + (h / 2), 
        RGB(255, 0, 255), 3);

    // round_rect - bottom right moving up/left
    canvas_fill_round_rect(&canvas, sw - 40 - __ishapes,   
        sh - 40 - __ishapes, 
        40, 40, 8, RGB(0, 255, 255));

    // canvas_draw_rect(&canvas, sw - 40 - __ishapes,   
    //     sh - 40 - __ishapes, 
    //     40, 40, RGB(255, 0, 0));

    if (__ishapes > rect2_height(&canvas.surface->rect)) {
        __ishapes = 0;
    }

    __ishapes++;
}

static void __test_rotation() {
    if (!display.can_rotate(&display)) {
        error(CODE_UNSUPPORTED, "display driver %s does not support rotation", debug_name_get(display.driver));
        return;
    }

    canvas_fill(&canvas, __fill_color);

    color_t colors[4] = {
        RGB(255, 0, 0), // red
        RGB(0, 255, 0), // green
        RGB(0, 0, 255), // blue
        RGB(255, 0, 255) // purple?
    };
    int r = 0;
    color_t color;

    for (int r = 0; r < 4; r++) {
        debug("rotation %d", r);
        color = colors[r];
        display.set_rotation(&display, r);
        // st7735_set_rotation(&st7735, r);
        
        for (int y = 0; y < rect2_height(&display.surface.rect); y++) {
            for (int x = 0; x < rect2_width(&display.surface.rect); x++) {
                canvas_draw_px(&canvas, x, y, color);
                sleep_us(100);
            }
        }
    }
}

static void __test_backlight() {
    if (__test_backlight && display.can_set_backlight(&display)) {
        backlight += backlight_dir;

        if (backlight <= 0) {
            backlight = 0;
            backlight_dir *= -1;
        } else if (backlight >= 1) {
            backlight = 1;
            backlight_dir *= -1;
        }

        display.set_backlight(&display, backlight);
    }
}

static void __frame_buf_dma_finished(event_t *event, void *sender, void *args, void *state) {
    __frames_drawn++;
    __frame_buf_ready = true;
}

static void __run_tests() {
    if (__test_gui) {
        gui_test_update();
    } else if (__test_fonts) {
        font_test_update();        
    } else {
        // __test_fill_color();
        __test_shapes();
        // __test_text();
        // __test_backlight();

        // gui_test_update();
    }

    __frame_buf_write();
}

static void __next_frame(event_t *event, void *sender, void *args, void *state) {
    __run_tests();
}

code_t display_test_update() {
    elapsed_frame += sys.clk.elapsed;
    elapsed_total += sys.clk.elapsed;
    frame_count++;

    ctrl_mgr_update();

    // if (btn1.is_held && !btn1.was_held) {
    //     __test_btn1_pressed(&btn1.on_pressed, &btn1, NULL, NULL);
    // }

    if (__test_gui) {
        prop_set_value(frame_count_prop, &frame_count, 1);
        prop_set_value(elapsed_total_prop, &elapsed_total, 1);
        prop_set_value(dpf_prop, &dpf, 1);
    }

    __frame_elapsed++;
    __test_elapsed += sys.clk.elapsed;

    if (elapsed_frame >= 1) {
        fps = (float)__frame_elapsed / elapsed_frame;
        dps = (float)__frames_drawn / elapsed_frame;

        if (__test_gui) {
            prop_set_value(fps_prop, &fps, 1);
            prop_set_value(dps_prop, &dps, 1);
        } 
        // else {
        //     debug("fps: %f", fps);
        //     debug("dps: %f", dps);
        // }

        elapsed_frame -= 1.0;
        __frame_elapsed = 0;
        __frames_drawn = 0;
    }
    

    if (__use_frame_buf && __use_dma) {
        if (!frame_buf_is_locked(&frame_buf)) {
            __run_tests();
        }
        // if (__frame_buf_ready || __dma_auto_update) {
        //     __run_tests();
        // }
    } else {
        __run_tests();
    }

    dpf = canvas.draw_count;
    canvas.draw_count = 0;

    return CODE_SUCCESS;
}

code_t display_test_enable(bool enabled) {
    // TODO: display_test_enable
    return CODE_SUCCESS;
}

code_t display_test_stop() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}