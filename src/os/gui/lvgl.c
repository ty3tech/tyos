#include "t3/gui/t3_lvgl.h"


#if OS_CAPS(GUI_LVGL)

static bool __is_lvgl_initialized = false;

static uint32_t __get_ticks_cb() {
    return (uint32_t)time_convert(get_ticks(), TIME_PREC_TICKS, TIME_PREC_MS);
}

static void __lv_display_flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {

    // if (lv_display_flush_is_last(disp)) {
    //     // TODO: Handle last flush
    // }
    
    lv_display_flush_ready(disp);
}


code_t lvgl_init(lvgl_interface_t *interface, canvas_t *canvas, ibuf_t *draw_bufs[3]) {
    validatecs(draw_bufs[0] != NULL, CODE_NULL_REF, "at least one draw buffer must be provided");
    
    if (!__is_lvgl_initialized) {
        lv_init();
        lv_tick_set_cb(__get_ticks_cb);
        __is_lvgl_initialized = true;
    }

    slen_t bd = color_mode_bytes_per_px(canvas->surface->color_mode);
    size2_t res = {
        .width = rect2_width(&canvas->surface->rect), 
        .height = rect2_height(&canvas->surface->rect)
    };

    len_t full_buf_size = res.width * res.height * bd;

    void *buf1 = draw_bufs[0]->buf;
    void *buf2 = NULL;
    void *buf3 = NULL;

    if (draw_bufs[1] != NULL) {
        if (draw_bufs[1]->size != draw_bufs[0]->size) {
            return error(CODE_INVALID_SIZE, "draw_bufs must have the same size");
        }
        buf2 = draw_bufs[1]->buf;
    }

    if (draw_bufs[2] != NULL) {
        if (draw_bufs[2]->size != draw_bufs[0]->size) {
            return error(CODE_INVALID_SIZE, "draw_bufs must have the same size");
        }
        buf3 = draw_bufs[2]->buf;
    }

    lv_display_t *lv_display = lv_display_create(res.width, res.height);
    lv_display_set_buffers(lv_display, buf1, buf2, draw_bufs[0]->size, LV_DISPLAY_RENDER_MODE_PARTIAL);

    if (buf3 != NULL) {
        // TODO: how to create the third buffer, call requires lv_draw_buf_t struct...
        // lv_display_set_3rd_draw_buffer(lv_display, buf3, draw_bufs[2]->size);
    }

    lv_display_set_flush_cb(lv_display, __lv_display_flush_cb);

    gui_interface_retained_init(&interface->base, GUI_IMPL_LVGL);

    return CODE_SUCCESS;
}

#endif