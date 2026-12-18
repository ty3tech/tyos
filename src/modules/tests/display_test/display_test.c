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
static code_t __start_test(uint8_t display_index, index_t test_index);
static code_t __end_test(display_tester_t *tester);



static display_mgr_t __display_mgr;
st7789v2_t st7789v2;
spi_bus_t *spi = NULL;
spi_master_t spi_master[BOARD_SPI_COUNT];
spi_slave_t spi_slave[DISPLAY_TEST_MAX_SPI_DISPLAYS];
spi_device_t spi_slave_device[DISPLAY_TEST_MAX_SPI_DISPLAYS];
// one of each per display. the manager config is kept after init: the display stack holds
// pointers into it (the resolution, for one).
static display_t __displays[MAX_DISPLAY_COUNT];
static managed_display_config_t __display_cfgs[MAX_DISPLAY_COUNT];
// one of each per I2C display. each display is on a bus of its own here (DISPLAY_I2C_INST),
// so each needs a master. two displays on one bus would share the first one's master.
static i2c_master_t __i2c_master[BOARD_I2C_COUNT];
static i2c_slave_t __i2c_slave[DISPLAY_TEST_MAX_I2C_DISPLAYS];
static i2c_device_t __i2c_slave_device[DISPLAY_TEST_MAX_I2C_DISPLAYS];
static managed_display_t *__disp = NULL;
static component_log_t __dbus_log;
static display_driver_type_t __disp_driver_types[] = DISPLAY_DRIVERS_AVAILABLE;
static display_bus_interface_t __bus_interfaces[MAX_DISPLAY_COUNT] = DISPLAY_BUS_INTERFACES;
static display_test_type_t __test_types[] = DISPLAY_TESTS_AVAILABLE;
#define DISPLAY_TEST_COUNT ARRAY_LEN(__test_types)
static uint8_t __spi_display_index = 0;
static uint8_t __i2c_display_index = 0;

#define DISPLAY_DRIVER_COUNT ARRAY_LEN(__disp_driver_types)

#define FRAME_BUF_TYPE (CFG_MOD_FRAME_BUF_COUNT ? FRAME_BUF_INIT_TYPE_ALLOC : FRAME_BUF_INIT_TYPE_NONE)

#define FRAME_BUF_CONFIG_ARGS FRAME_BUF_CONFIG(.dma_config = { .use_dma = CFG_MOD_USE_DMA }, .double_buffer = (CFG_MOD_FRAME_BUF_COUNT > 1))

static bool __use_perf_counters = false;
static bool __is_enabled = true;
static bool __is_stopped = false;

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
    type == DISPLAY_TEST_LVGL ? "LVGL" : \
    type == DISPLAY_TEST_FONTS ? "FONTS" : \
    type == DISPLAY_TEST_REL_SHAPES ? "REL_SHAPES" : \
    type == DISPLAY_TEST_INVALID ? "INVALID" : "UNKNOWN")


#define CONFIGURE_SSD1306_I2C(_cfg) \
    (_cfg)->driver_type = DISPLAY_DRIVER_SSD1306; \
    (_cfg)->bus_config.bus_type = DISPLAY_MGR_BUS_TYPE_I2C; \
    /* assigned as a whole: bus_config.i2c shares its storage with bus_config.spi, which */ \
    /* is what the config's defaults were written to (see display_mgr_bus_config_t) */ \
    (_cfg)->bus_config.i2c = DISPLAY_MGR_I2C_CONFIG( \
        .inst_num = DISPLAY_I2C_INST(__i2c_display_index), \
        .addr = DISPLAY_I2C_ADDR(__i2c_display_index), \
        .scl = DISPLAY_PIN_SCL(__i2c_display_index), \
        .sda = DISPLAY_PIN_SDA(__i2c_display_index), \
        .master = &__i2c_master[__i2c_display_index], \
        .slave = &__i2c_slave[__i2c_display_index], \
        .slave_device = &__i2c_slave_device[__i2c_display_index] \
    ); \
    (_cfg)->rotation = DISPLAY_SSD1306_ROTATION; \
    (_cfg)->display_config.bus_params.log = &__dbus_log; \
    (_cfg)->frame_buf.type = FRAME_BUF_TYPE; \
    (_cfg)->frame_buf.config = FRAME_BUF_CONFIG_ARGS; \
    __i2c_display_index++;

#define CONFIGURE_SSD1309_SPI(_cfg) \
    (_cfg)->driver_type = DISPLAY_DRIVER_SSD1309; \
    (_cfg)->bus_config.bus_type = DISPLAY_MGR_BUS_TYPE_SPI; \
    (_cfg)->bus_config.spi.inst_num = __spi_display_index; \
    (_cfg)->bus_config.spi.master = &spi_master[__spi_display_index]; \
    (_cfg)->bus_config.spi.slave = &spi_slave[__spi_display_index]; \
    (_cfg)->bus_config.spi.slave_device = &spi_slave_device[__spi_display_index]; \
    (_cfg)->bus_config.spi.sck = DISPLAY_PIN_SCK(__spi_display_index); \
    (_cfg)->bus_config.spi.mosi = DISPLAY_PIN_MOSI(__spi_display_index); \
    (_cfg)->bus_config.spi.cs = DISPLAY_PIN_CS(__spi_display_index); \
    (_cfg)->bus_config.spi.dc = DISPLAY_PIN_DC(__spi_display_index); \
    (_cfg)->bus_config.spi.rst = DISPLAY_PIN_RST(__spi_display_index); \
    (_cfg)->frame_buf.type = FRAME_BUF_TYPE; \
    (_cfg)->frame_buf.config = FRAME_BUF_CONFIG_ARGS; \
    __spi_display_index++;

#define CONFIGURE_SSD1351_SPI(_cfg) \
    (_cfg)->driver_type = DISPLAY_DRIVER_SSD1351; \
    (_cfg)->bus_config.bus_type = DISPLAY_MGR_BUS_TYPE_SPI; \
    (_cfg)->bus_config.spi.inst_num = __spi_display_index; \
    (_cfg)->bus_config.spi.master = &spi_master[__spi_display_index]; \
    (_cfg)->bus_config.spi.slave = &spi_slave[__spi_display_index]; \
    (_cfg)->bus_config.spi.slave_device = &spi_slave_device[__spi_display_index]; \
    (_cfg)->bus_config.spi.sck = DISPLAY_PIN_SCK(__spi_display_index); \
    (_cfg)->bus_config.spi.mosi = DISPLAY_PIN_MOSI(__spi_display_index); \
    (_cfg)->bus_config.spi.cs = DISPLAY_PIN_CS(__spi_display_index); \
    (_cfg)->bus_config.spi.dc = DISPLAY_PIN_DC(__spi_display_index); \
    (_cfg)->bus_config.spi.rst = DISPLAY_PIN_RST(__spi_display_index); \
    (_cfg)->frame_buf.type = FRAME_BUF_TYPE; \
    (_cfg)->frame_buf.config = FRAME_BUF_CONFIG_ARGS; \
    __spi_display_index++;
#define CONFIGURE_ST7735(_cfg) 
#define CONFIGURE_ST7789_SPI(_cfg) \
    (_cfg)->driver_type = DISPLAY_DRIVER_ST7789; \
    (_cfg)->resolution = &SIZE2(DISPLAY_ST7789_WIDTH(__spi_display_index), DISPLAY_ST7789_HEIGHT(__spi_display_index)); \
    /* the manager's own rotation field: it copies it over display_config.rotation */ \
    (_cfg)->rotation = DISPLAY_ST7789_ROTATION(__spi_display_index); \
    (_cfg)->bus_config.bus_type = DISPLAY_MGR_BUS_TYPE_SPI; \
    (_cfg)->bus_config.spi.inst_num = __spi_display_index; \
    (_cfg)->bus_config.spi.master = &spi_master[__spi_display_index]; \
    (_cfg)->bus_config.spi.slave = &spi_slave[__spi_display_index]; \
    (_cfg)->bus_config.spi.slave_device = &spi_slave_device[__spi_display_index]; \
    (_cfg)->bus_config.spi.sck = DISPLAY_ST7789_SCK(__spi_display_index); \
    (_cfg)->bus_config.spi.mosi = DISPLAY_ST7789_SDA(__spi_display_index); \
    (_cfg)->bus_config.spi.cs = DISPLAY_ST7789_CS(__spi_display_index); \
    (_cfg)->bus_config.spi.dc = DISPLAY_ST7789_DC(__spi_display_index); \
    (_cfg)->bus_config.spi.rst = DISPLAY_ST7789_RST(__spi_display_index); \
    (_cfg)->bus_config.spi.blk = DISPLAY_ST7789_BLK(__spi_display_index); \
    (_cfg)->display_config.backlight.active_mode = DISPLAY_ST7789_BLK_ACTIVE(__spi_display_index); \
    (_cfg)->display_config.backlight.level = DISPLAY_ST7789_BLK_LEVEL(__spi_display_index); \
    (_cfg)->display_config.inversion = DISPLAY_ST7789_INVERSION(__spi_display_index); \
    (_cfg)->display_config.bus_params.baudrate = DISPLAY_ST7789_BAUDRATE(__spi_display_index); \
    (_cfg)->display_config.bus_params.log = &__dbus_log; \
    (_cfg)->frame_buf.type = FRAME_BUF_TYPE; \
    (_cfg)->frame_buf.config = FRAME_BUF_CONFIG_ARGS; \
    __spi_display_index++;


#define CONFIGURE_DISPLAY_DRIVER_FOR(_type, _iface, _cfg) \
    if (_type == DISPLAY_DRIVER_SSD1306) { \
        if (_iface == DISPLAY_BUS_INTERFACE_I2C) { CONFIGURE_SSD1306_I2C(_cfg); } \
        else fatal(CODE_UNIMPLEMENTED, "display driver type %d with bus interface %d config not implemented", _type, _iface); \
    } \
    else if (_type == DISPLAY_DRIVER_SSD1309) { \
        if (_iface == DISPLAY_BUS_INTERFACE_SPI4 || _iface == DISPLAY_BUS_INTERFACE_SPI3) { CONFIGURE_SSD1309_SPI(_cfg); } \
        else fatal(CODE_UNIMPLEMENTED, "display driver type %d with bus interface %d config not implemented", _type, _iface); \
    } \
    else if (_type == DISPLAY_DRIVER_SSD1351) { \
        if (_iface == DISPLAY_BUS_INTERFACE_SPI4 || _iface == DISPLAY_BUS_INTERFACE_SPI3) { CONFIGURE_SSD1351_SPI(_cfg); } \
        else fatal(CODE_UNIMPLEMENTED, "display driver type %d with bus interface %d config not implemented", _type, _iface); } \
    else if (_type == DISPLAY_DRIVER_ST7735) { CONFIGURE_ST7735(_cfg); } \
    else if (_type == DISPLAY_DRIVER_ST7789) { \
        if (_iface == DISPLAY_BUS_INTERFACE_SPI4 || _iface == DISPLAY_BUS_INTERFACE_SPI3) { CONFIGURE_ST7789_SPI(_cfg); } \
        else fatal(CODE_UNIMPLEMENTED, "display driver type %d with bus interface %d config not implemented", _type, _iface); \
    } \
    else fatal(CODE_UNIMPLEMENTED, "display driver type %d with bus interface %d config not implemented", _type, _iface);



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



code_t display_test_init(module_t *self, module_reg_t *reg) {
#if CFG_MOD_ST7789_DIAG
    return st7789_diag_init();
#endif
#if CFG_MOD_SSD1309_DIAG
    return ssd1309_diag_init();
#endif
    // return CODE_SUCCESS;

    if (DISPLAY_TEST_COUNT < 1) {
        fatal(CODE_UNINITIALIZED, "At least one display test must be enabled");
    }

    // TODO: initialize any components, allocate any memory etc. that the module will need to run
    code_t result = CODE_SUCCESS;

    sleep_ms(250); // to allow vregs to stabilize?
    
    try_fail(display_mgr_init(&__display_mgr));

    for (int i = 0; i < DISPLAY_COUNT; i++) {
        display_driver_type_t driver_type = __disp_driver_types[i];
        display_bus_interface_t bus_iface = __bus_interfaces[i];
        // start each display from the defaults, so nothing carries over from the last one
        managed_display_config_t cfg = MANAGED_DISPLAY_CONFIG(.display = &__displays[i]);
        CONFIGURE_DISPLAY_DRIVER_FOR(driver_type, bus_iface, &cfg);

        if (cfg.driver_type == DISPLAY_DRIVER_NONE) {
            error(CODE_INVALID_TYPE, "display %d driver type %d config not implemented", i, driver_type);
            continue;
        }

        debug("adding display %d with driver type %d...", i, driver_type);

        try_fail(display_mgr_add_display(&__display_mgr, &cfg));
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

    code_t result = CODE_NONE;

    // loop through all available tests and attempt to start the one at test_index
    for (int t = 0; t < DISPLAY_TEST_COUNT; t++) {
        index_t next_test = (test_index + t) % DISPLAY_TEST_COUNT;
        display_test_type_t test_type = __test_types[next_test];
        tester->state->test_index = next_test;
        tester->test_type = test_type;
        
        switch (test_type) {
            case DISPLAY_TEST_FLASH_FILL:
                info(">>>> starting flash fill test for display %d", tester->state->display_index);
                result = flash_fill_test_init(tester);
                break;
            case DISPLAY_TEST_PIXEL_FLOOD:
                info(">>>> starting pixel flood test for display %d", tester->state->display_index);
                result = px_flood_test_init(tester);
                break;
            case DISPLAY_TEST_SHAPES:
                info(">>>> starting shapes test for display %d", tester->state->display_index);
                result = shapes_test_init(tester);
                break;
            case DISPLAY_TEST_GUI:
                info(">>>> starting GUI test for display %d", tester->state->display_index);
                result = gui_test_init(tester);
                break;
            case DISPLAY_TEST_LVGL:
                info(">>>> starting LVGL test for display %d", tester->state->display_index);
                result = lvgl_test_init(tester);
                break;
            case DISPLAY_TEST_FONTS:
                info(">>>> starting font test for display %d", tester->state->display_index);
                result = font_test_init(tester);
                break;
            case DISPLAY_TEST_REL_SHAPES:
                info(">>>> starting relative shapes test for display %d", tester->state->display_index);
                result = rel_shapes_test_init(tester);
                break;
            default:
                tester->test_type = DISPLAY_TEST_NONE;
                result = error(CODE_INVALID_TYPE, "invalid test type: %d", test_type);
        }

        if (IS_FAILURE(result)) {
            warn("display %d: test %d failed to start with code %d. ", tester->state->display_index, test_type, result);

            // end will cleanup any resources from the failed test
            tester->is_enabled = false;
            // disabled tester will not attempt to start any more tests within __end_test.
            try(__end_test(tester));
        } else {
            tester->state->canvas.clear_color = tester->state->fill_color;
            tester->is_enabled = true;

            return result;
        }
    }

    // we have looped through all tests and none could start successfully, disable the tester
    tester->is_enabled = false;
    // disabled tester will not attempt to start any more tests within __end_test.
    try(__end_test(tester));
    return error(CODE_INIT_FAIL , "display %d: all tests failed to start! display tester will be disabled.", tester->state->display_index);
}

static code_t __end_test(display_tester_t *tester) {
    display_test_state_t *state = tester->state;

    if (tester->state->mgd_display->frame_buf != NULL && frame_buf_is_locked(tester->state->mgd_display->frame_buf)) {
        // if the frame buffer from the previous test hasn't finished, wait for it to complete
        try(frame_buf_await(tester->state->mgd_display->frame_buf, TICKS_FROM_SEC(2)));
    }

    // clear anything that was left on the canvas/frame_buf from the previous test
    canvas_clear(&state->canvas);
    
    if (tester->dispose) {
        tester->dispose(tester);
    }

    // grab next_index before we reset the tester
    index_t next_index = (state->test_index + 1) % DISPLAY_TEST_COUNT;
    __reset_tester(tester);

    if (tester->is_enabled) {
        // only start the next test if the tester was previously enabled,
        // otherwise this may have only been called for cleanup.

        // after the last test, go round again
        if_not_try(__start_test(state->display_index, next_index)) {
            return error(_os_code, "display %d: test %d did not start", state->display_index, (int)next_index);
        }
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

code_t display_test_start(module_t *self) {
#if CFG_MOD_ST7789_DIAG
    return CODE_SUCCESS;
#endif
#if CFG_MOD_SSD1309_DIAG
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

    int failed_starts = 0;

    for (int i = 0; i < DISPLAY_COUNT; i++) {
        if_not_try(__start_test(i, display_test_mod.display_state[i].test_index)) {
            failed_starts++;
        }
    }

    if (failed_starts == DISPLAY_COUNT) {
        return fatal(_os_code, "all display tests failed to start");
    } else if (failed_starts > 0) {
        warn("some display tests failed to start");
        return CODE_PARTIAL_SUCCESS;
    } else {
        info("all display tests started successfully");
        return CODE_SUCCESS;
    }
}

code_t display_test_get_streams(module_t *self, stream_t **send, stream_t **recv) {
    // TODO: assign comm components to the provided stream refs
    send = NULL;
    recv = NULL;
    
    return CODE_SUCCESS;
}

static char __label_text_buf[32];

code_t display_test_update(module_t *self) {
    if (!__is_enabled || __is_stopped) {
        return CODE_SUCCESS;
    }
#if CFG_MOD_ST7789_DIAG
    return st7789_diag_cycle();
#endif
#if CFG_MOD_SSD1309_DIAG
    return ssd1309_diag_cycle();
#endif

    for (int i = 0; i < DISPLAY_COUNT; i++) {
        display_tester_t *tester = &display_test_mod.display_tests[i];
        if (!tester->is_enabled) {
            continue;
        }
        tester->state->frame_count++;
        tester->state->frame_elapsed += sys.clk.elapsed;
        tester->state->test_elapsed += sys.clk.elapsed;

        if (tester->state->frame_elapsed >= 1.0) {
            tester->state->fps = (float)tester->state->frame_count / tester->state->frame_elapsed;
            tester->state->dps = (float)tester->state->draw_count / tester->state->frame_elapsed;
            tester->state->frame_elapsed -= 1.0;
            tester->state->frame_count = 0;
            tester->state->draw_count = 0;
        }
        tester->state->frame_count++;
        
        if (tester->state->mgd_display->frame_buf != NULL && frame_buf_is_locked(tester->state->mgd_display->frame_buf)) {
            float prev_progress = tester->state->fb_progress;
            tester->state->fb_progress = frame_buf_get_write_progress(tester->state->mgd_display->frame_buf);
            if (tester->state->fb_progress >= 1.0) {
                tester->state->fb_finished_frames++;
                // info("Display test: %s frame buffer write progress: %.2f", DISPLAY_TEST_NAME(test->test_type), test->state->fb_progress);
            } else if (tester->state->fb_progress != prev_progress) {
                // info("Display test: %s frame buffer write progress: %.2f", DISPLAY_TEST_NAME(test->test_type), test->state->fb_progress);
            } else {
                warn("Display test %s on display %d: frame buffer is locked but write progress has not changed.", DISPLAY_TEST_NAME(tester->test_type), i);
            }

            if (tester->state->fb_finished_frames >= 20) {
                // we've reached at least 20 frames with dma at 100% and fb still locked... try to reinit dma?
                warn("Display test %s on display %d: frame buffer write progress has reached 100%% for over 20 frames but frame buffer is still locked. attempting to reinit DMA.", DISPLAY_TEST_NAME(tester->test_type), i);
                // try(frame_buf_update(test->state->mgd_display->frame_buf));
                // try(frame_buf_dma_reinit(test->state->mgd_display->frame_buf));
            } else if (tester->state->fb_finished_frames == 10) {
                warn("Display test %s on display %d: frame buffer write progress has reached 100%% for 10 frames but frame buffer is still locked. attempting to unlock it now.", DISPLAY_TEST_NAME(tester->test_type), i);
                // try(frame_buf_update(test->state->mgd_display->frame_buf));
            }
            
            continue;
        }

        tester->state->fb_finished_frames = 0;

        if (tester->state->test_elapsed >= MAX_TEST_DURATION_SECONDS) {
            warn("Display test: %s has exceeded the maximum test duration and will be ended.", DISPLAY_TEST_NAME(tester->test_type));
            try(__end_test(tester));
            continue;
        }
        
        if (tester->update != NULL) {
            code_t result = tester->update(tester);
            if (IS_FAILURE(result)) {
                error(_os_code, "Display test: %s failed during update, skipping to next test.", DISPLAY_TEST_NAME(tester->test_type));
                try(__end_test(tester));
                continue;
            } else if (result == CODE_COMPLETED) {
                info("Display test: %s completed successfully.", DISPLAY_TEST_NAME(tester->test_type));
                try(__end_test(tester));
                continue;
            }
        }
        
        if (tester->test_type == DISPLAY_TEST_NONE) {
            // test has finished, don't continue drawing it
            continue;
        }

        tester->state->draw_count++;
        tester->state->dpf = tester->state->canvas.draw_count;
        tester->state->canvas.draw_count = 0;

#if CFG_SHOW_FRAME_STATS
        snprintf(__label_text_buf, sizeof(__label_text_buf), "FPS: %.2f  DPS: %.2f DPF: %d", tester->state->fps, tester->state->dps, tester->state->dpf);
        canvas_draw_text(&tester->state->canvas, 0, 0, __label_text_buf, tester->state->stroke_color, NULL, &ascii_font, 1, NULL);
#endif

        if (tester->state->mgd_display->frame_buf != NULL) {
            // not through try(): it logs every failure, and CODE_NOT_CONNECTED is expected
            // on every frame while a display is unplugged
            code_t write_result = frame_buf_write_to_display(tester->state->mgd_display->frame_buf, tester->state->mgd_display->display);
            if (write_result == CODE_NOT_CONNECTED) {
                // the display layer sets it up again when it is back, so keep the test
                // going and keep sending frames
                continue;
            }
            if (IS_FAILURE(write_result)) {
                error(write_result, "Display test: %s failed to write frame buffer to display.", DISPLAY_TEST_NAME(tester->test_type));
                try(__end_test(tester));
                continue;
            }
        }
    }

    return CODE_SUCCESS;
}

code_t display_test_enable(module_t *self, bool enabled) {
    // TODO: display_test_enable
    __is_enabled = enabled;
    return CODE_SUCCESS;
}

code_t display_test_stop(module_t *self) {
    // TODO: called before the module is unloaded, used to clean up any used resources
    __is_stopped = true;

    for (int i = 0; i < DISPLAY_COUNT; i++) {
        display_tester_t *tester = &display_test_mod.display_tests[i];
        if (tester != NULL) {
            try(__end_test(tester));
        }
    }

    return CODE_SUCCESS;
}
