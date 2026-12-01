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

#define DISPLAY_TEST_NAME(type) \
    (type == DISPLAY_TEST_FLASH_FILL ? "FLASH_FILL" : \
    type == DISPLAY_TEST_PIXEL_FLOOD ? "PIXEL_FLOOD" : \
    type == DISPLAY_TEST_SHAPES ? "SHAPES" : \
    type == DISPLAY_TEST_GUI ? "GUI" : \
    type == DISPLAY_TEST_FONTS ? "FONTS" : \
    type == DISPLAY_TEST_REL_SHAPES ? "REL_SHAPES" : \
    type == DISPLAY_TEST_INVALID ? "INVALID" : "UNKNOWN")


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



static void __reset_tester(display_tester_t *tester) {
    
    tester->test_type = DISPLAY_TEST_NONE;
    tester->update = NULL;
    tester->dispose = NULL;
    tester->context = NULL;
    tester->hide_draw_stats = false;

    if (tester->state != NULL) {
        tester->state->test_index = 0;
        tester->state->fps = 0;
        tester->state->dps = 0;
        tester->state->frame_count = 0;
        tester->state->draw_count = 0;
        tester->state->frame_elapsed = 0;
        tester->state->test_elapsed = 0;
        tester->state->fb_finished_frames = 0;
    }
}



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

        display_tester_t *test = &display_test_mod.display_tests[i];
        display_test_state_t *state = &display_test_mod.display_state[i];
        test->state = state;
        __reset_tester(test);

        event_init(&test->on_completed);
        event_subscribe(&test->on_completed, __on_test_completed, test);

        state->display_index = i;
        state->mgd_display = disp;
        state->driver_index = __display_driver_indices[i];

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
        state->canvas.clear_color = state->fill_color;
        canvas_set_text_wrap(&state->canvas, TEXT_WRAP_CHAR);
        canvas_fill(&state->canvas, state->fill_color);

        info("successfully added display %d with driver type %d", i, driver_type);
    }

    
    return result;
}

// starts the test at test_index in __test_types (DISPLAY_TESTS_AVAILABLE) on a display
static code_t __start_test(uint8_t display_index, index_t test_index) {
    display_tester_t *tester = &display_test_mod.display_tests[display_index];

    if (test_index < 0 || test_index >= DISPLAY_TEST_COUNT) {
        return error(CODE_INDEX_OUT_OF_RANGE, "test index %d is past the end of DISPLAY_TESTS_AVAILABLE", (int)test_index);
    }

    tester->state->test_index = test_index;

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

    tester->state->canvas.clear_color = tester->state->fill_color;


    return CODE_SUCCESS;
}

static code_t __end_test(display_tester_t *tester) {
    display_test_state_t *state = tester->state;
    // clear anything that was left on the canvas/frame_buf from the previous test
    canvas_clear(&state->canvas);

    if (tester->state->mgd_display->frame_buf != NULL && frame_buf_is_locked(tester->state->mgd_display->frame_buf)) {
        // if the frame buffer from the previous test hasn't finished, wait for it to complete
        try(frame_buf_await(tester->state->mgd_display->frame_buf, TICKS_FROM_SEC(2)));
    }
    if (tester->dispose) {
        tester->dispose(tester);
    }

    index_t next_index = (state->test_index + 1) % DISPLAY_TEST_COUNT;
    __reset_tester(tester);

    // after the last test, go round again
    if_not_try(__start_test(state->display_index, next_index)) {
        return error(_os_code, "display %d: test %d did not start", state->display_index, (int)next_index);
    }

    return CODE_SUCCESS;
}

// a test emits on_completed from inside its own update. by the time that call returns
// here the test's context has been freed and the next test is set up, so a test must
// return straight after emitting.
static void __on_test_completed(event_args_t *eargs) {
    display_tester_t *tester = (display_tester_t *)eargs->sender;
    try(__end_test(tester));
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

static char __label_text_buf[32];

code_t display_test_update() {
#if CFG_MOD_ST7789_DIAG
    return st7789_diag_cycle();
#endif

    for (int i = 0; i < DISPLAY_COUNT; i++) {
        display_tester_t *test = &display_test_mod.display_tests[i];
        test->state->frame_count++;
        test->state->frame_elapsed += sys.clk.elapsed;
        test->state->test_elapsed += sys.clk.elapsed;

        if (test->state->frame_elapsed >= 1.0) {
            test->state->fps = (float)test->state->frame_count / test->state->frame_elapsed;
            test->state->dps = (float)test->state->draw_count / test->state->frame_elapsed;
            test->state->frame_elapsed -= 1.0;
            test->state->frame_count = 0;
            test->state->draw_count = 0;
        }
        test->state->frame_count++;
        
        if (test->state->mgd_display->frame_buf != NULL && frame_buf_is_locked(test->state->mgd_display->frame_buf)) {
            float prev_progress = test->state->fb_progress;
            test->state->fb_progress = frame_buf_get_write_progress(test->state->mgd_display->frame_buf);
            if (test->state->fb_progress >= 1.0) {
                test->state->fb_finished_frames++;
                // info("Display test: %s frame buffer write progress: %.2f", DISPLAY_TEST_NAME(test->test_type), test->state->fb_progress);
            } else if (test->state->fb_progress != prev_progress) {
                // info("Display test: %s frame buffer write progress: %.2f", DISPLAY_TEST_NAME(test->test_type), test->state->fb_progress);
            } else {
                warn("Display test: %s frame buffer is locked but write progress has not changed.", DISPLAY_TEST_NAME(test->test_type));
            }

            if (test->state->fb_finished_frames >= 20) {
                // we've reached at least 20 frames with dma at 100% and fb still locked... try to reinit dma?
                warn("Display test: %s frame buffer write progress has reached 100%% for over 20 frames but frame buffer is still locked. attempting to reinit DMA.", DISPLAY_TEST_NAME(test->test_type));
                // try(frame_buf_update(test->state->mgd_display->frame_buf));
                // try(frame_buf_dma_reinit(test->state->mgd_display->frame_buf));
            } else if (test->state->fb_finished_frames == 10) {
                warn("Display test: %s frame buffer write progress has reached 100%% for 10 frames but frame buffer is still locked. attempting to unlock it now.", DISPLAY_TEST_NAME(test->test_type));
                // try(frame_buf_update(test->state->mgd_display->frame_buf));
            }
            
            continue;
        }

        test->state->fb_finished_frames = 0;

        if (test->state->test_elapsed >= MAX_TEST_DURATION_SECONDS) {
            warn("Display test: %s has exceeded the maximum test duration and will be ended.", DISPLAY_TEST_NAME(test->test_type));
            try(__end_test(test));
            continue;
        }
        
        if (test->update != NULL) {
            code_t result = test->update(test);
            if (IS_FAILURE(result)) {
                error(_os_code, "Display test: %s failed during update, skipping to next test.", DISPLAY_TEST_NAME(test->test_type));
                try(__end_test(test));
                continue;
            } else if (result == CODE_COMPLETED) {
                info("Display test: %s completed successfully.", DISPLAY_TEST_NAME(test->test_type));
                try(__end_test(test));
                continue;
            }
        }
        
        if (test->test_type == DISPLAY_TEST_NONE) {
            // test has finished, don't continue drawing it
            continue;
        }

        test->state->draw_count++;
        test->state->dpf = test->state->canvas.draw_count;
        test->state->canvas.draw_count = 0;

#if CFG_SHOW_FRAME_STATS
        snprintf(__label_text_buf, sizeof(__label_text_buf), "FPS: %.2f  DPS: %.2f DPF: %d", test->state->fps, test->state->dps, test->state->dpf);
        canvas_draw_text(&test->state->canvas, 0, 0, __label_text_buf, test->state->stroke_color, NULL, &ascii_font, 1, NULL);
#endif

        if (test->state->mgd_display->frame_buf != NULL) {
            if_not_try(frame_buf_write_to_display(test->state->mgd_display->frame_buf, test ->state->mgd_display->display)) {
                error(_os_code, "Display test: %s failed to write frame buffer to display.", DISPLAY_TEST_NAME(test->test_type));
                try(__end_test(test));
                continue;
            }
        }
    }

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
