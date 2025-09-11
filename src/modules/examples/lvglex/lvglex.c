#include "t3/modules/examples/lvglex/module.h"
#include "t3/sys/os.h"


// BACKLIGHT
#define DISPLAY0_PIN_BLK 15
// RESET
#define DISPLAY0_PIN_RST 14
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

#define DISPLAY0_WIDTH 320
#define DISPLAY0_HEIGHT 170
#define DISPLAY0_BYTES_PER_PX 2
#define DISPLAY_BUF_COUNT 2
#define DISPLAY_BUFF_DIV 1
#define DISPLAY0_BUFFER_SIZE ((DISPLAY0_WIDTH * DISPLAY0_HEIGHT * DISPLAY0_BYTES_PER_PX) / DISPLAY_BUFF_DIV)

static spi_slave_t __spi_slave;
static spi_device_t __spi_dev;
static canvas_t __canvas;
static byte_t __fb_bytes[DISPLAY_BUF_COUNT][DISPLAY0_BUFFER_SIZE];
static ibuf_t __fb_bufs[DISPLAY_BUF_COUNT];
static display_t *__default_display = NULL;
static lv_display_t *__lv_display = NULL;

static int __ex_num = -1;
static id32_t __timer_id = ID32_INVALID;
static lvgl_example_t *__example = NULL;
static frame_buf_t __frame_buf;

static code_t __on_scene_begin(gui_scene_t *scene) {
    return CODE_SUCCESS;
}

static code_t __on_scene_end(gui_scene_t *scene) {
    return CODE_SUCCESS;
}

static code_t __on_scene_after_draw(gui_scene_t *scene) {
    return CODE_SUCCESS;
}

static code_t __on_scene_before_draw(gui_scene_t *scene) {
    return CODE_SUCCESS;
}

static gui_input_handler_result_t __on_handle_gui_input(gui_engine_t *engine, gui_input_mgr_t *input_mgr) {
    return GUI_INPUT_HANDLER_RESULT_UNHANDLED;
}

code_t lvglex_init() {
    try_fail(display_mgr_init(&lvglex_mod.display_mgr));

    display_mgr_display_config_t config = DISPLAY_MGR_DISPLAY_CONFIG(
        .driver_type = DISPLAY_DRIVER_ST7789v2,
        .rotation = DRAWING_SURFACE_ROTATION_90,
        .resolution = {.width = 170, .height = 320},
        .bus_config = DISPLAY_MGR_BUS_CONFIG(
            .bus_type = DISPLAY_MGR_BUS_TYPE_SPI,
            .spi = DISPLAY_MGR_SPI_CONFIG(
                .inst_num = DISPLAY0_SPI_INST,
                .spi_dev = &__spi_dev,
                .spi_slave = &__spi_slave,
                .sck = DISPLAY0_PIN_SCK,
                .mosi = DISPLAY0_PIN_MOSI,
                .cs = DISPLAY0_PIN_CS,
                .dc = DISPLAY0_PIN_DC,
                .rst = DISPLAY0_PIN_RST,
                .blk = DISPLAY0_PIN_BLK
            )
        )
    );
    
    try_fail(display_mgr_add_display(&lvglex_mod.display_mgr, &config));
    
    if (DISPLAY_BUF_COUNT > 0) {
        for (int i = 0; i < DISPLAY_BUF_COUNT; i++) {
            ibuf_init(&__fb_bufs[i], __fb_bytes[i], sizeof(__fb_bytes[i]), DATATYPE_BYTE, false);
        }
    } else {
        error(CODE_INVALID_OPERATION, "DISPLAY_BUF_COUNT must be greater than 0 to use LVGL");
    }

    ibuf_t *draw_bufs[3] = {NULL, NULL, NULL};
    if (DISPLAY_BUF_COUNT > 0) {
        draw_bufs[0] = &__fb_bufs[0];
    }
    if (DISPLAY_BUF_COUNT > 1) {
        draw_bufs[1] = &__fb_bufs[1];
    }
    if (DISPLAY_BUF_COUNT > 2) {
        draw_bufs[2] = &__fb_bufs[2];
    }

    __default_display = display_mgr_get_default(&lvglex_mod.display_mgr);

    validatecs(__default_display != NULL, CODE_UNINITIALIZED, "no default display available");

    frame_buf_config_t fb_cfg = FRAME_BUF_CONFIG(
        .buffers = __fb_bufs,
        .double_buffer = (DISPLAY_BUF_COUNT > 1),
        .use_dma = true,
    );
    try_fail(frame_buf_from_display(&__frame_buf, __default_display, &fb_cfg));

    lv_display_t *__lv_display = NULL;

    try_fail(lvgl_init(&lvglex_mod.lvgl, draw_bufs));
    try_fail(lvgl_display_create(&lvglex_mod.lvgl, &__frame_buf.surface, &__lv_display));

    if (__lv_display != NULL) {
        __default_display->impl = __lv_display;
    }

    try_fail(canvas_init(&__canvas, &__frame_buf.surface, NULL));

    gui_engine_config_t gui_cfg = {
        .on_begin_scene = __on_scene_begin,
        .on_end_scene = __on_scene_end,
        .on_after_scene_draw = __on_scene_after_draw,
        .on_before_scene_draw = __on_scene_before_draw,
        .on_handle_input = __on_handle_gui_input
    };
    gui_engine_init(&lvglex_mod.gui, &lvglex_mod.lvgl.base.base, &__canvas, &gui_cfg);

    if (lvglex_mod.examples.count > 0) {
        for (int i = 0; i < lvglex_mod.examples.count; i++) {
            lvgl_example_t *example = arraylist_get(&lvglex_mod.examples, i);
            if (example != NULL && example->init != NULL) {
                example->init();
            }
        }
    }

    return CODE_SUCCESS;
}

code_t lvglex_get_streams(stream_t **send, stream_t **recv) {
    // TODO: assign comm components to the provided stream refs
    *send = NULL;
    *recv = NULL;

    return CODE_UNIMPLEMENTED;
}

static void __change_example(timed_func_t *timer) {
    if (lvglex_mod.examples.count == 0) {
        error(CODE_UNINITIALIZED, "no examples available");
        return;
    }

    if (__example != NULL) {
        if (__example->stop != NULL) {
            __example->stop();
        }
        gui_engine_set_scene(&lvglex_mod.gui, NULL);
    }

    __example = NULL;
    __ex_num++;

    if (__ex_num >= lvglex_mod.examples.count) {
        __ex_num = 0;
    }

    info("running example: %d", __ex_num + 1);

    __example = arraylist_get(&lvglex_mod.examples, __ex_num);
    if (__example != NULL && __example->start != NULL) {
        gui_engine_set_scene(&lvglex_mod.gui, &__example->start()->base.base);
    } else {
        error(CODE_UNINITIALIZED, "example%d start function is NULL", __ex_num + 1);
    }
}

code_t lvglex_start() {
    // TODO: called on first frame when the module should start functioning
    __timer_id = os_reg_func_delay(__timer_id, 0,
        time_convert(2, TIME_PREC_S, TIME_PREC_TICKS),PRIORITY_DEFAULT, __change_example, NULL);

    return CODE_SUCCESS;
}

code_t lvglex_enable(bool enabled) {
    // TODO: called when the system is suspending or resuming the module
    // this is a good place to enable or disable any hardware components
    // or other resources that are not needed when the module is not running
    // this is also a good place to start or stop any threads that are not needed
    // when the module is not running
    return CODE_SUCCESS;
}

code_t lvglex_update() {
    // TODO: called every frame while the module is still running
    // lv_refr_now(NULL);
    if (lvglex_mod.gui.scene != NULL) {
        try_fail_seq(
            gui_engine_update(&lvglex_mod.gui),
            gui_engine_draw(&lvglex_mod.gui));
    }
    return CODE_SUCCESS;
}

code_t lvglex_stop() {
    // TODO: called before the module is stopped, used to stop any running processes 
    // but should leave the module in a state where it can be started again
    return CODE_SUCCESS;
}

code_t lvglex_dispose() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}

code_t lvglex_add_example(lvgl_example_t *example) {
    validatecs(example != NULL, CODE_NULL_REF, "example is NULL");
    validatecs(example->init != NULL, CODE_NULL_REF, "example init function is NULL");
    validatecs(example->start != NULL, CODE_NULL_REF, "example start function is NULL");
    validatecs(example->stop != NULL, CODE_NULL_REF, "example stop function is NULL");

    if (lvglex_mod.examples.count == 0) {
        try_fail(arraylist_init(&lvglex_mod.examples, &ARRAYLIST_CONFIG()));
    }

    try_fail(arraylist_add(&lvglex_mod.examples, example));

    info("added example: %p", example);

    return CODE_SUCCESS;
}

void lvglex_register_example(void *args) {
    lvgl_example_t *example = (lvgl_example_t *)args;
    try(lvglex_add_example(example));
}
