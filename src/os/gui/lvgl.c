#include "t3/gui/lvgl.h"


code_t lvgl_init(lvgl_interface_t *interface, canvas_t *canvas, ibuf_t *draw_buf) {
    lv_init();

    return CODE_SUCCESS;
}