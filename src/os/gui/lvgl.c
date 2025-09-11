#include "t3/gui/t3_lvgl.h"
#include "t3/ic/displays/frame_buf.h"


#if OS_CAPS(GUI_LVGL)

static bool __is_lvgl_initialized = false;

static lv_display_rotation_t __rotation_to_lvgl(drawing_surface_rotation_t rotation) {
    switch (rotation) {
        case DRAWING_SURFACE_ROTATION_0:
            return LV_DISPLAY_ROTATION_0;
        case DRAWING_SURFACE_ROTATION_90:
            return LV_DISPLAY_ROTATION_90;
        case DRAWING_SURFACE_ROTATION_180:
            return LV_DISPLAY_ROTATION_180;
        case DRAWING_SURFACE_ROTATION_270:
            return LV_DISPLAY_ROTATION_270;
        default:
            return LV_DISPLAY_ROTATION_0;
    }
}

static drawing_surface_rotation_t __lvgl_to_rotation(lv_display_rotation_t rotation) {
    switch (rotation) {
        case LV_DISPLAY_ROTATION_0:
            return DRAWING_SURFACE_ROTATION_0;
        case LV_DISPLAY_ROTATION_90:
            return DRAWING_SURFACE_ROTATION_90;
        case LV_DISPLAY_ROTATION_180:
            return DRAWING_SURFACE_ROTATION_180;
        case LV_DISPLAY_ROTATION_270:
            return DRAWING_SURFACE_ROTATION_270;
        default:
            return DRAWING_SURFACE_ROTATION_0;
    }
}

static lv_color_t __color_to_lvgl(color_t color, color_mode_t input_color_mode, color_ch_t *out_alpha) {
    color_channels_t channels;
    color_get_channels(&color, input_color_mode, &channels);
    *out_alpha = channels.a;
    return lv_color_make(channels.r, channels.g, channels.b);
}

static color_t __lvgl_to_color(lv_color_t lv_color, color_mode_t output_color_mode) {
    color_channels_t channels = {
        .r = lv_color.red,
        .g = lv_color.green,
        .b = lv_color.blue,
        .a = 255
    };
    color_t color;
    color_channels_convert(&channels, output_color_mode, &color);
    return color;
}

static lv_color_format_t __color_mode_to_lvgl(color_mode_t mode) {
    switch (mode) {
        case COLOR_MODE_MONO:
            return LV_COLOR_FORMAT_I1;
        case COLOR_MODE_RGB111:
            return LV_COLOR_FORMAT_I2;
        case COLOR_MODE_RGB444:
            return LV_COLOR_FORMAT_I4;
        case COLOR_MODE_RGB565:
            return LV_COLOR_FORMAT_RGB565;
        case COLOR_MODE_BGR565:            
            return LV_COLOR_FORMAT_RGB565_SWAPPED;
        case COLOR_MODE_RGB888:
            return LV_COLOR_FORMAT_RGB888;
        case COLOR_MODE_ARGB8888:
        case COLOR_MODE_RGBA8888:
            return LV_COLOR_FORMAT_ARGB8888;
        case COLOR_MODE_8BIT:
            return LV_COLOR_FORMAT_I8;
        default:
            return LV_COLOR_FORMAT_UNKNOWN;
    }
}

static color_mode_t __lvgl_to_color_mode(lv_color_format_t cf) {
    switch (cf) {
        case LV_COLOR_FORMAT_I1:
            return COLOR_MODE_MONO;
        case LV_COLOR_FORMAT_I2:
            return COLOR_MODE_RGB111;
        case LV_COLOR_FORMAT_I4:
            return COLOR_MODE_RGB444;
        case LV_COLOR_FORMAT_RGB565:
            return COLOR_MODE_RGB565;
        case LV_COLOR_FORMAT_RGB565_SWAPPED:
            return COLOR_MODE_BGR565;            
        case LV_COLOR_FORMAT_RGB888:
            return COLOR_MODE_RGB888;
        case LV_COLOR_FORMAT_ARGB8888:
            return COLOR_MODE_ARGB8888;
        case LV_COLOR_FORMAT_I8:
            return COLOR_MODE_8BIT;
        default:
            return COLOR_MODE_DEFAULT;
    }
}

static uint32_t __get_ticks_cb() {
    return (uint32_t)time_convert(get_ticks(), TIME_PREC_TICKS, TIME_PREC_MS);
}

static void __lv_display_flush_wait_cb(lv_display_t * disp) {
    lvgl_interface_t *interface = lv_display_get_user_data(disp);

    // TODO: have the process yield to the OS and check back next frame
    while (interface->is_draw_pending) {
        sleep_ms(1);
    }
    
    if (lv_display_flush_is_last(disp)) {
        error(CODE_INVALID_STATE, "__lv_display_flush_wait_cb: draw completed event fired, but lv_display_flush_is_last() == false");
    }
    lv_display_flush_ready(disp);
}

static void __lv_draw_complete_handler(event_args_t *eargs) {
    lv_display_t *disp = eargs->state;
    lvgl_interface_t *interface = lv_display_get_user_data(disp);
    drawing_surface_t *surface = lv_display_get_driver_data(disp);

    if (interface->is_draw_pending) {
        // if (lv_display_flush_is_last(disp)) {
        //     error(CODE_INVALID_STATE, "__lv_display_flush_wait_cb: draw completed event fired, but lv_display_flush_is_last() == false");
        // }
        // lv_display_flush_ready(disp);

        event_unsubscribe(&surface->on_draw_completed, __lv_draw_complete_handler);
        interface->is_draw_pending = false;
    } else {
        error(CODE_INVALID_STATE, "__lv_draw_complete_handler: draw completed event fired, but no draw was pending");
    }
}

static void __lv_display_flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {
    lvgl_interface_t *interface = lv_display_get_user_data(disp);
    drawing_surface_t *surface = lv_display_get_driver_data(disp);
    rect2_t rect = {
        .tl = {area->x1, area->y1},
        .br = {area->x2, area->y2}
    };

    if (surface->surface_type == DRAWING_SURFACE_TYPE_FRAMEBUF) {
        frame_buf_t *fb = surface->impl;
        frame_buf_set_active_buffers(fb, NULL, px_map);
    }
    
    code_t result = surface->draw(surface, &rect, px_map);

    if (FAILURE) {
        error(_os_code, "__lv_display_flush_cb: surface->draw failed");
        return;
    }

    // lv_display_flush_ready(disp);

    // if (lv_display_flush_is_last(disp)) {
    //     // TODO: Handle last flush
    // }

    if (result == CODE_IN_PROGRESS) {
        interface->is_draw_pending = true;
        event_subscribe(&surface->on_draw_completed, __lv_draw_complete_handler, disp);
        lv_display_set_flush_wait_cb(disp, __lv_display_flush_wait_cb);
    } else {
        lv_display_flush_ready(disp);
    }
}


code_t lvgl_init(lvgl_interface_t *interface, ibuf_t *draw_bufs[3]) {
    validatecs(draw_bufs[0] != NULL, CODE_NULL_REF, "at least one draw buffer must be provided");
    
    if (!__is_lvgl_initialized) {
        lv_init();
        lv_tick_set_cb(__get_ticks_cb);
        __is_lvgl_initialized = true;
    }

    // slen_t bd = color_mode_bytes_per_px(surface->color_mode);
    // size2_t res = {
    //     .width = rect2_width(&surface->rect), 
    //     .height = rect2_height(&surface->rect)
    // };

    // len_t full_buf_size = res.width * res.height * bd;

    interface->is_draw_pending = false;
    interface->draw_bufs[0] = draw_bufs[0];
    interface->draw_bufs[1] = draw_bufs[1];
    interface->draw_bufs[2] = draw_bufs[2];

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

    // lv_display_t *lv_display = lv_display_create(res.width, res.height);
    // lv_display_set_buffers(lv_display, buf1, buf2, draw_bufs[0]->size, LV_DISPLAY_RENDER_MODE_PARTIAL);
    // lv_display_set_user_data(lv_display, interface);
    // lv_display_set_driver_data(lv_display, surface);


    // if (buf3 != NULL) {
    //     // TODO: how to create the third buffer, call requires lv_draw_buf_t struct...
    //     // lv_display_set_3rd_draw_buffer(lv_display, buf3, draw_bufs[2]->size);
    // }

    // lv_display_set_flush_cb(lv_display, __lv_display_flush_cb);

    gui_interface_retained_init(&interface->base, GUI_IMPL_LVGL);
    interface->base.impl = interface;

    return CODE_SUCCESS;
}

static void __on_rotation_changed(event_args_t *eargs) {
    drawing_surface_t *surface = eargs->sender;
    lv_display_t *lv_display = surface->impl;
    lv_display_set_rotation(lv_display, __rotation_to_lvgl(surface->rotation));
}

code_t lvgl_display_create(lvgl_interface_t *interface, drawing_surface_t *surface, lv_display_t **out_lv_display) {
    if (!__is_lvgl_initialized) {
        return error(CODE_UNINITIALIZED, "lvgl is not initialized, call lvgl_init() first");
    }

    slen_t bd = color_mode_bytes_per_px(surface->color_mode);
    size2_t res = drawing_surface_get_dimensions(surface, true);

    len_t full_buf_size = res.width * res.height * bd;
    lv_display_render_mode_t render_mode = interface->draw_bufs[0]->size < full_buf_size ? LV_DISPLAY_RENDER_MODE_PARTIAL : LV_DISPLAY_RENDER_MODE_DIRECT;

    lv_display_t *lv_display = lv_display_create(res.width, res.height);
    lv_display_delete_refr_timer(lv_display);
    lv_display_set_color_format(lv_display, __color_mode_to_lvgl(surface->color_mode));
    lv_display_set_buffers(lv_display, interface->draw_bufs[0]->buf, interface->draw_bufs[1]->buf, interface->draw_bufs[0]->size, render_mode);
    lv_display_set_user_data(lv_display, interface);
    lv_display_set_driver_data(lv_display, surface);

    // rotation is accounted for in the drawing surface (display/frame_buf/etc.) so we don't want
    // to tell lvgl to also rotate or we will get a double rotation. just have lvgl render the
    // calculated resolution and we will translate that when writing to the surface
    // lv_display_set_rotation(lv_display, __rotation_to_lvgl(surface->rotation));

#if OS_CAPS(CORE_EVENTS)
    event_subscribe(&surface->on_rotation_changed, __on_rotation_changed, interface);
#endif

    if (surface->impl == NULL) {
        surface->impl = lv_display;
    }

    if (interface->draw_bufs[2] != NULL) {
        // TODO: how to create the third buffer, call requires lv_draw_buf_t struct...
        // lv_display_set_3rd_draw_buffer(lv_display, buf3, draw_bufs[2]->size);
    }

    lv_display_set_flush_cb(lv_display, __lv_display_flush_cb);

    if (out_lv_display != NULL) {
        *out_lv_display = lv_display;
    }

    return CODE_SUCCESS;
}

// TODO: canvas
code_t lvgl_canvas_init(lvgl_interface_t *iface, icanvas_t *out_canvas) {
        
    out_canvas->impl = iface;
    return CODE_UNIMPLEMENTED;
}

void __lvgl_canvas_draw_triangle(canvas_t *self, pt1_t x0, pt1_t y0, pt1_t x1, pt1_t y1, pt1_t x2, pt1_t y2, color_t color, dim_t thickness) {
    // lvgl_interface_t *iface = self->impl;

    // /*Create a buffer for the canvas*/
    // LV_DRAW_BUF_DEFINE_STATIC(draw_buf, rect2_width(&self->surface->rect), 
    //     rect2_height(&self->surface->rect), __color_mode_to_lvgl(self->surface->color_mode));
    // LV_DRAW_BUF_INIT_STATIC(draw_buf);

    // /*Create a canvas and initialize its palette*/
    // lv_obj_t * canvas = lv_canvas_create(lv_screen_active());
    // lv_canvas_set_draw_buf(canvas, &draw_buf);
    // lv_canvas_fill_bg(canvas, lv_color_hex3(0xccc), LV_OPA_COVER);
    // lv_obj_center(canvas);

    // lv_layer_t layer;
    // lv_canvas_init_layer(canvas, &layer);

    // lv_draw_triangle_dsc_t tri_dsc;
    // lv_draw_triangle_dsc_init(&tri_dsc);
    // tri_dsc.p[0].x = x0;
    // tri_dsc.p[0].y = y0;
    // tri_dsc.p[1].x = x1;
    // tri_dsc.p[1].y = y1;
    // tri_dsc.p[2].x = x2;
    // tri_dsc.p[2].y = y2;

    // color_ch_t alpha;
    // tri_dsc.color = __color_to_lvgl(iface, color, &alpha);
    // tri_dsc.opa = alpha;

    // lv_draw_triangle(&layer, &tri_dsc);

    // lv_canvas_finish_layer(canvas, &layer);
}

static lvgl_scene_t *__get_lvgl_scene(gui_scene_t *scene) {
    if (scene == NULL) {
        error(CODE_NULL_REF, "__get_lvgl_scene: gui_scene is NULL");
        return NULL;
    }
    if (scene->impl == NULL) {
        error(CODE_NULL_REF, "__get_lvgl_scene: gui_scene->impl is NULL");
        return NULL;
    }
    gui_scene_retained_t *retained_scene = (gui_scene_retained_t *)scene->impl;
    if (retained_scene->impl == NULL) {
        error(CODE_NULL_REF, "__get_lvgl_scene: gui_retained_scene->impl is NULL");
        return NULL;
    }
    return (lvgl_scene_t *)retained_scene->impl;
}

static code_t __gui_scene_enter(gui_scene_t *scene) {
    lvgl_scene_t *self = __get_lvgl_scene(scene);
    validatec(self != NULL, CODE_NULL_REF);

    if (self->on_enter) {
        try_fail(self->on_enter(self));
    }
    
    return CODE_SUCCESS;
}

static code_t __gui_scene_update(gui_scene_t *scene) {
    lvgl_scene_t *self = __get_lvgl_scene(scene);
    validatec(self != NULL, CODE_NULL_REF);

    if (self->on_update) {
        try_fail(self->on_update(self));
    }

    return CODE_SUCCESS;
}

static code_t __gui_scene_draw(gui_scene_t *scene) {
    lvgl_scene_t *self = __get_lvgl_scene(scene);
    validatec(self != NULL, CODE_NULL_REF);

    if (self->on_draw) {
        try_fail(self->on_draw(self));
    }

    // TODO: make this configurable if we can figure out why their built-in timer isn't working...
    // also if this logic can be moved to the "interface" would seem more appropriate...
    lv_display_refr_timer(NULL);

    return CODE_SUCCESS;
}

static gui_input_handler_result_t __gui_scene_handle_input(gui_scene_t *scene, gui_input_mgr_t *input_mgr) {
    lvgl_scene_t *self = __get_lvgl_scene(scene);
    validatec(self != NULL, CODE_NULL_REF);

    if (self->handle_input) {
        return self->handle_input(self, input_mgr);
    }

    return GUI_INPUT_HANDLER_RESULT_UNHANDLED;
}

static code_t __gui_scene_exit(gui_scene_t *scene) {
    lvgl_scene_t *self = __get_lvgl_scene(scene);
    validatec(self != NULL, CODE_NULL_REF);

    if (self->on_exit) {
        try_fail(self->on_exit(self));
    }

    return CODE_SUCCESS;
}

static code_t __gui_scene_dispose(gui_scene_t *scene) {
    lvgl_scene_t *self = __get_lvgl_scene(scene);
    validatec(self != NULL, CODE_NULL_REF);

    if (self->on_dispose) {
        try_fail(self->on_dispose(self));
    }

    return CODE_SUCCESS;
}

code_t lvgl_scene_init(lvgl_scene_t *self, lvgl_interface_t *iface, char *name, lvgl_scene_config_t *config) {
    validatec(self != NULL && iface != NULL && name != NULL, CODE_NULL_REF);
    
    if (config == NULL) {
        config = &LVGL_SCENE_CONFIG();
    }

    config->base.on_scene_enter = __gui_scene_enter;
    config->base.on_scene_exit = __gui_scene_exit;
    config->base.on_scene_update = __gui_scene_update;
    config->base.on_scene_draw = __gui_scene_draw;
    config->base.on_scene_handle_input = __gui_scene_handle_input;
    config->base.on_scene_dispose = __gui_scene_dispose;

    try_fail(gui_scene_retained_init(&self->base, &iface->base, name, &config->base));

    self->iface = iface;
    self->base.impl = self;

    self->on_update = config->scene_update_handler;
    self->on_draw = config->scene_draw_handler;
    self->on_enter = config->scene_enter_handler;
    self->on_exit = config->scene_exit_handler;
    self->on_dispose = config->scene_dispose_handler;
    self->handle_input = config->scene_input_handler;

    return CODE_SUCCESS;
}


#endif