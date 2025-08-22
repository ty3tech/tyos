#include "t3/gui/t3_lvgl.h"


#if OS_CAPS(GUI_LVGL)

static uint32_t __get_ticks_cb() {
    return (uint32_t)time_convert(get_ticks(), TIME_PREC_TICKS, TIME_PREC_MS);
}

code_t lvgl_init(lvgl_interface_t *interface, canvas_t *canvas, ibuf_t *draw_buf) {
    lv_init();
    lv_tick_set_cb(__get_ticks_cb);

    lv_display_t * display1 = lv_display_create(0, 0);

    return CODE_SUCCESS;
}

#endif