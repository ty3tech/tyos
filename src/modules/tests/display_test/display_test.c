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

#include "t3/gui/fonts/ascii.h"
#include "t3/gui/fonts/mono_oblique_12pt_7b.h"
#include "t3/gui/fonts/mono_oblique_12pt_sub.h"
#include "t3/io/controls.h"
#include "t3/gui/nuklear.h"


#if HAL_CAPS(PIO) && __RP2__
#include "t3/rp2/display.h"
#endif




static void __on_test_completed(event_args_t *eargs);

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
st7789v2_t st7789v2;
spi_bus_t *spi = NULL;
spi_master_t spi_master;
spi_slave_t spi_slave[2];
spi_device_t spi_slave_device[2];
i2c_t *i2c = NULL;
i2c_dev_t ssd1306_i2c;
// canvas_t canvas;
// frame_buf_t frame_buf;



static display_mgr_t __display_mgr;
// one of each per display. the manager config is kept after init: the display stack holds
// pointers into it (the resolution, for one).
static display_t __displays[MAX_DISPLAY_COUNT];
static size2_t __resolutions[MAX_DISPLAY_COUNT];
static managed_display_config_t __display_cfgs[MAX_DISPLAY_COUNT];
static i2c_dev_t __i2c_dev[2];
static managed_display_t *__disp = NULL;
static component_log_t __dbus_log;
static display_driver_type_t __disp_driver_types[] = DISPLAY_DRIVERS_AVAILABLE;
static display_test_type_t __test_types[] = DISPLAY_TESTS_AVAILABLE;
#define DISPLAY_TEST_COUNT ARRAY_LEN(__test_types)

static index_t __display_driver_indices[MAX_DISPLAY_COUNT] = {0};
#define DISPLAY_DRIVER_COUNT ARRAY_LEN(__disp_driver_types)
#define DISPLAY_DRIVER_INDEX(_n) (__display_driver_indices[_n])

#define FRAME_BUF_TYPE (CFG_MOD_USE_FRAME_BUF ? FRAME_BUF_INIT_TYPE_ALLOC : FRAME_BUF_INIT_TYPE_NONE)
// #define FRAME_BUF_DMA_CONFIG_ARGS (CFG_MOD_USE_DMA ? &FRAMEBUF_DMA_CONFIG(.use_dma = CFG_MOD_USE_DMA) : NULL)

#define FRAME_BUF_CONFIG_ARGS FRAME_BUF_CONFIG(.dma_config = { .use_dma = CFG_MOD_USE_DMA })

static bool __use_perf_counters = false;

#if HAL_CAPS(PIO) && __RP2__
static bool __test_pio = CFG_MOD_TEST_PIO;
display_bus_custom_interface_t *custom_display_interface = NULL;
rp2_pio_display_bus_interface_spi4_t pio_display_interface;
#else
static bool __test_pio = false;
#endif

static bool __frame_buf_ready = true;

static void __frame_buf_dma_finished(event_args_t *eargs);
static void __test_frame_buf_dma();
static void __next_frame(event_args_t *eargs);


// static void __ssd1306_config(uint8_t disp_num, managed_display_config_t *cfg) {
#define CONFIGURE_SSD1306(_n, _cfg) \
    _cfg->driver_type = DISPLAY_DRIVER_SSD1306; \
    _cfg->bus_config.bus_type = DISPLAY_MGR_BUS_TYPE_I2C; \
    _cfg->bus_config.i2c.i2c_dev = &__i2c_dev[_n]; \
    _cfg->bus_config.i2c.inst_num = DISPLAY_I2C_INST(_n); \
    _cfg->bus_config.i2c.addr = DISPLAY_I2C_ADDR(_n); \
    _cfg->bus_config.i2c.scl = DISPLAY_PIN_SCL(_n); \
    _cfg->bus_config.i2c.sda = DISPLAY_PIN_SDA(_n); \
    _cfg->display_config.bus_params.log = &__dbus_log; \
    _cfg->frame_buf.type = FRAME_BUF_TYPE; \
    _cfg->frame_buf.config = FRAME_BUF_CONFIG_ARGS;

#define CONFIGURE_SSD1309(_n, _cfg) 
#define CONFIGURE_SSD1351(_n, _cfg)
#define CONFIGURE_ST7735(_n, _cfg) 
#define CONFIGURE_ST7789V2(_n, _cfg) \
    _cfg->driver_type = DISPLAY_DRIVER_ST7789v2; \
    __resolutions[_n] = SIZE2(DISPLAY_ST7789_WIDTH(_n), DISPLAY_ST7789_HEIGHT(_n)); \
    _cfg->resolution = &__resolutions[_n]; \
    /* the manager's own rotation field: it copies it over display_config.rotation */ \
    _cfg->rotation = DISPLAY_ST7789_ROTATION(_n); \
    _cfg->bus_config.bus_type = DISPLAY_MGR_BUS_TYPE_SPI; \
    _cfg->bus_config.spi.inst_num = _n; \
    _cfg->bus_config.spi.master = &spi_master; \
    _cfg->bus_config.spi.slave = &spi_slave[_n]; \
    _cfg->bus_config.spi.slave_device = &spi_slave_device[_n]; \
    _cfg->bus_config.spi.sck = DISPLAY_ST7789_SCK(_n); \
    _cfg->bus_config.spi.mosi = DISPLAY_ST7789_SDA(_n); \
    _cfg->bus_config.spi.cs = DISPLAY_ST7789_CS(_n); \
    _cfg->bus_config.spi.dc = DISPLAY_ST7789_DC(_n); \
    _cfg->bus_config.spi.rst = DISPLAY_ST7789_RST(_n); \
    _cfg->bus_config.spi.blk = DISPLAY_ST7789_BLK(_n); \
    _cfg->display_config.backlight.active_mode = DISPLAY_ST7789_BLK_ACTIVE(_n); \
    _cfg->display_config.backlight.level = DISPLAY_ST7789_BLK_LEVEL(_n); \
    _cfg->display_config.inversion = DISPLAY_ST7789_INVERSION(_n); \
    _cfg->display_config.bus_params.baudrate = DISPLAY_ST7789_BAUDRATE(_n); \
    _cfg->display_config.bus_params.log = &__dbus_log; \
    _cfg->frame_buf.type = FRAME_BUF_TYPE; \
    _cfg->frame_buf.config = FRAME_BUF_CONFIG_ARGS; \

// typedef struct {
//     inst_num_t inst_num;
//     inst_num_t sck;
//     inst_num_t mosi;
//     inst_num_t miso;
//     inst_num_t cs;
//     inst_num_t dc;
//     inst_num_t rst;
//     inst_num_t blk;
//     spi_slave_t *spi_slave;
//     spi_device_t *spi_dev;
// } display_mgr_spi_config_t;


#define CONFIGURE_DISPLAY_DRIVER_FOR(_type, _n, _cfg) \
    if (_type == DISPLAY_DRIVER_SSD1306) { CONFIGURE_SSD1306(_n, _cfg); } \
    else if (_type == DISPLAY_DRIVER_SSD1309) { CONFIGURE_SSD1309(_n, _cfg); } \
    else if (_type == DISPLAY_DRIVER_SSD1351) { CONFIGURE_SSD1351(_n, _cfg); } \
    else if (_type == DISPLAY_DRIVER_ST7735) { CONFIGURE_ST7735(_n, _cfg); } \
    else if (_type == DISPLAY_DRIVER_ST7789v2) { CONFIGURE_ST7789V2(_n, _cfg); } \
    else fatal(CODE_UNIMPLEMENTED, "display driver type %d config not implemented", _type);

code_t display_test_init() {
#if CFG_MOD_ST7789_DIAG
    return st7789_diag_init();
#endif
    // return CODE_SUCCESS;

    if (DISPLAY_TEST_COUNT < 1) {
        fatal(CODE_UNINITIALIZED, "At least one display test must be enabled");
    }

    // TODO: initialize any components, allocate any memory etc. that the module will need to run
    code_t result = CODE_SUCCESS;

    sleep_ms(250); // to allow vregs to stabilize?
    
    try_fail(display_mgr_init(&__display_mgr));

    // initial display to driver index mapping
    // display i uses driver (i * DISPLAY_DRIVER_OFFSET), wrapping round the driver list
    for (int i = 0; i < DISPLAY_COUNT; i++) {
        __display_driver_indices[i] = (i * DISPLAY_DRIVER_OFFSET) % DISPLAY_DRIVER_COUNT;
    }
    
    for (int i = 0; i < DISPLAY_COUNT; i++) {
        if (__display_driver_indices[i] == -1) {
            error(CODE_INDEX_OUT_OF_RANGE, "display %d driver index out of range", i);
            __display_driver_indices[i] = 0;
        }

        display_driver_type_t driver_type = __disp_driver_types[__display_driver_indices[i]];
        // start each display from the defaults, so nothing carries over from the last one
        managed_display_config_t *cfg = &__display_cfgs[i];
        *cfg = MANAGED_DISPLAY_CONFIG(.display = &__displays[i]);
        CONFIGURE_DISPLAY_DRIVER_FOR(driver_type, i, cfg);

        if (cfg->driver_type == DISPLAY_DRIVER_NONE) {
            error(CODE_INVALID_TYPE, "display %d driver type %d config not implemented", i, driver_type);
            continue;
        }

        debug("adding display %d with driver type %d...", i, driver_type);

        try_fail(display_mgr_add_display(&__display_mgr, cfg));
        managed_display_t *disp = NULL;
        try_fail(display_mgr_get_display(&__display_mgr, i, &disp));

        validatecsf(disp != NULL, CODE_NOT_FOUND, "display_mgr_get_display returned null display for index %d", i);

        display_test_state_t *state = &display_test_mod.display_state[i];
        state->display_index = i;
        state->mgd_display = disp;
        state->driver_index = __display_driver_indices[i];
        state->test_index = 0;
        state->fps = 0;
        state->dps = 0;
        state->dpf = 0;
        state->frame_count = 0;

        disp->display->bus.log->config.threshold = LOG_WARN;

        // TODO: not sure exactly why we're doing this... may have had some logical reason at one point
        // but not sure now why only mono displays should have inverted colors?
        if (color_mode_bitdepth(display_get_color_mode(disp->display)) == 1) {
            state->fill_color = GRAYSCALE(0x00);
            state->stroke_color = GRAYSCALE(0xff);
        } else {
            state->fill_color = GRAYSCALE(0xff);
            state->stroke_color = GRAYSCALE(0x00);
        }
        canvas_init(&state->canvas, disp->frame_buf != NULL ? &disp->frame_buf->surface : &disp->display->surface, NULL);
        canvas_set_text_wrap(&state->canvas, TEXT_WRAP_CHAR);
        canvas_fill(&state->canvas, state->fill_color);

        info("successfully added display %d with driver type %d", i, driver_type);
    }

    for (int i = 0; i < DISPLAY_COUNT; i++) {
        display_tester_t *test = &display_test_mod.display_tests[i];
        test->state = &display_test_mod.display_state[i];
        test->test_type = DISPLAY_TEST_NONE;
        test->update = NULL;
        test->dispose = NULL;
        test->context = NULL;
        event_init(&test->on_completed);
        event_subscribe(&test->on_completed, __on_test_completed, test);
    }

    
    return result;
}

// starts the test at test_index in __test_types (DISPLAY_TESTS_AVAILABLE) on a display
static code_t __start_test(uint8_t display_index, index_t test_index) {
    display_tester_t *tester = &display_test_mod.display_tests[display_index];

    if (test_index < 0 || test_index >= DISPLAY_TEST_COUNT) {
        return error(CODE_INDEX_OUT_OF_RANGE, "test index %d is past the end of DISPLAY_TESTS_AVAILABLE", (int)test_index);
    }

    display_test_type_t test_type = __test_types[test_index];
    tester->test_type = test_type;
    
    switch (test_type) {
        case DISPLAY_TEST_FLASH_FILL:
            info(">>>> starting flash fill test for display %d", tester->state->display_index);
            try_fail(flash_fill_test_init(tester));
            break;
        case DISPLAY_TEST_PIXEL_FLOOD:
            info(">>>> starting pixel flood test for display %d", tester->state->display_index);
            try_fail(px_flood_test_init(tester));
            break;
        case DISPLAY_TEST_SHAPES:
            info(">>>> starting shapes test for display %d", tester->state->display_index);
            try_fail(shapes_test_init(tester));
            break;
        case DISPLAY_TEST_GUI:
            info(">>>> starting GUI test for display %d", tester->state->display_index);
            try_fail(gui_test_init(tester));
            break;
        case DISPLAY_TEST_FONTS:
            info(">>>> starting font test for display %d", tester->state->display_index);
            try_fail(font_test_init(tester));
            break;
        case DISPLAY_TEST_REL_SHAPES:
            info(">>>> starting relative shapes test for display %d", tester->state->display_index);
            try_fail(rel_shapes_test_init(tester));
            break;
        default:
            tester->test_type = DISPLAY_TEST_NONE;
            return error(CODE_INVALID_TYPE, "invalid test type: %d", test_type);
    }

    return CODE_SUCCESS;
}

// a test emits on_completed from inside its own update. by the time that call returns
// here the test's context has been freed and the next test is set up, so a test must
// return straight after emitting.
static void __on_test_completed(event_args_t *eargs) {
    display_tester_t *tester = (display_tester_t *)eargs->sender;
    display_test_state_t *state = tester->state;

    if (tester->dispose) {
        tester->dispose(tester);
    }
    tester->update = NULL;
    tester->dispose = NULL;
    tester->context = NULL;
    tester->test_type = DISPLAY_TEST_NONE;

    // after the last test, go round again
    state->test_index = (state->test_index + 1) % DISPLAY_TEST_COUNT;

    if_not_try(__start_test(state->display_index, state->test_index)) {
        error(_os_code, "display %d: test %d did not start", state->display_index, (int)state->test_index);
    }
}

code_t display_test_start() {
#if CFG_MOD_ST7789_DIAG
    return CODE_SUCCESS;
#endif
    // TODO: called on first frame when the module should start functioning
    // return simple_st7789_test();
    
#if OS_CAPS(CORE_PERF)
    if (__use_perf_counters) {
        perf_counters_set_enabled(true);
        perf_group_set_auto_print(PROF_GROUP, time_convert(5, TIME_PREC_S, TIME_PREC_TICKS));
    }
#endif

    for (int i = 0; i < DISPLAY_COUNT; i++) {
        try_fail(__start_test(i, display_test_mod.display_state[i].test_index));
    }

    return CODE_SUCCESS;
}

code_t display_test_get_streams(stream_t **send, stream_t **recv) {
    // TODO: assign comm components to the provided stream refs
    send = NULL;
    recv = NULL;
    
    return CODE_SUCCESS;
}

// static void __frame_buf_write() {
//     if (__use_frame_buf && (!__use_dma || (__use_dma && !__dma_auto_update))) {
//         __frame_buf_ready = false;
//         code_t result = frame_buf_write_to_display(&frame_buf, &display_test_mod.display);
//     }

//     if (!__use_dma) {
//         __frames_drawn++;
//     }
// }

// static void __test_fill() {
//     canvas_fill(&canvas, color16(randu16()));
// }

// float backlight = 1.0;
// float backlight_dir = -0.1;
// uint16_t iupdate = 0;
// uint8_t iword = 0;
// char *words[4] = {
//     "hello word",
//     "testing stuff",
//     "and now for something completely different",
//     "fin"
// };

// static void __test_text() {
//     if (__test_elapsed > 2.0) {
//         iword++;
//         if (iword >= 4) {
//             iword = 0;
//         }
//         __test_elapsed = 0;
//     }

//     char *word = words[iword];
    
//     canvas_fill(&canvas, fill_color);
//     canvas_draw_text(&canvas, 10, 10, word, GRAYSCALE(255), NULL, &ascii_font, 1, NULL);
//     canvas_draw_text(&canvas, 10, 40, word, GRAYSCALE(255), NULL, &mono_oblique_12pt_7b_font, 1, NULL);
// }

// static void __test_backlight() {
//     if (__test_backlight && display_test_mod.display.can_set_backlight(&display_test_mod.display)) {
//         backlight += backlight_dir;

//         if (backlight <= 0) {
//             backlight = 0;
//             backlight_dir *= -1;
//         } else if (backlight >= 1) {
//             backlight = 1;
//             backlight_dir *= -1;
//         }

//         display_test_mod.display.set_backlight(&display_test_mod.display, backlight);
//     }
// }

// static void __frame_buf_dma_finished(event_args_t *eargs) {
//     __frames_drawn++;
//     __frame_buf_ready = true;
// }

// static void __run_tests() {
//     if (__test_shapes) {
//         PROF_FUNC(shape_test_update, PROF_GROUP);
//         PROF_FUNC(__frame_buf_write, PROF_GROUP);
//     } else if (__test_gui) {
//         gui_test_update();
//     } else if (__test_fonts) {
//         font_test_update();        
//     } else {
//         error(CODE_INVALID_ACTION, "no test selected");
//     }
// }

// static void __next_frame(event_args_t *eargs) {
//     __run_tests();
// }

code_t display_test_update() {
#if CFG_MOD_ST7789_DIAG
    return st7789_diag_cycle();
#endif
    // sleep_ms(1000); // to allow vregs to stabilize?

    // return simple_st7789_test();

    // return CODE_SUCCESS;
    elapsed_frame += sys.clk.elapsed;
    elapsed_total += sys.clk.elapsed;
    frame_count++;

    // ctrl_mgr_update();

    for (int i = 0; i < DISPLAY_COUNT; i++) {
        display_tester_t *test = &display_test_mod.display_tests[i];

        test->state->frame_count++;
        
        if (test->update != NULL) {
            test->update(test);
        }
    }

    // if (__test_gui) {
    //     prop_set_value(frame_count_prop, &frame_count, 1);
    //     prop_set_value(elapsed_total_prop, &elapsed_total, 1);
    //     prop_set_value(dpf_prop, &dpf, 1);
    // }

    // __frame_elapsed++;
    // __test_elapsed += sys.clk.elapsed;

    // if (elapsed_frame >= 1) {
    //     fps = (float)__frame_elapsed / elapsed_frame;
    //     dps = (float)__frames_drawn / elapsed_frame;

    //     if (__test_gui) {
    //         prop_set_value(fps_prop, &fps, 1);
    //         prop_set_value(dps_prop, &dps, 1);
    //     } 
    //     // else {
    //     //     debug("fps: %f", fps);
    //     //     debug("dps: %f", dps);
    //     // }

    //     elapsed_frame -= 1.0;
    //     __frame_elapsed = 0;
    //     __frames_drawn = 0;
    // }
    

    // if (__use_frame_buf && __use_dma) {
    //     if (!frame_buf_is_locked(&frame_buf)) {
    //         __run_tests();
    //     }
    //     // if (__frame_buf_ready || __dma_auto_update) {
    //     //     __run_tests();
    //     // }
    // } else {
    //     __run_tests();
    // }

    // dpf = canvas.draw_count;
    // canvas.draw_count = 0;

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