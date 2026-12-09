#include "t3/gui/t3_lvgl.h"
#include "t3/ic/displays/display.h"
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

lv_color_t lvgl_color(color_t color) {
    color_channels_t channels;
    color_get_channels(&color, COLOR_MODE_RGBA8888, &channels);
    lv_color_t lv_color = {
        .red = channels.r,
        .green = channels.g,
        .blue = channels.b,
    };
    return lv_color;
}

lv_color32_t lvgl_color32(color_t color) {
    color_channels_t channels;
    color_get_channels(&color, COLOR_MODE_RGBA8888, &channels);
    lv_color32_t lv_color = {
        .red = channels.r,
        .green = channels.g,
        .blue = channels.b,
        .alpha = channels.a
    };
    return lv_color;
}

// static bool __get_glyph_dsc(const lv_font_t *lv_font, lv_font_glyph_dsc_t * dsc_out,
//     uint32_t letter, uint32_t letter_next) {
//     lvgl_interface_t *iface = lv_font->user_data;
//     font_t *font = lv_font->dsc;
//     font_family_t *fam = font->get_family(font);

//     size2_t tsize = font->measure_text16(font, lvgl_display_get_active(iface)->surface, 0, 0, letter, font->get_font_size(font), 1);
    
//     dsc_out->adv_w = tsize.width;
//     dsc_out->box_w = tsize.width;
//     dsc_out->box_h = tsize.height;
//     dsc_out->ofs_x = 0;
//     dsc_out->ofs_y = 0;
//     dsc_out->format = LV_FONT_GLYPH_FORMAT_A1;
//     return true;
// }

// static const void * __get_glyph_bitmap(lv_font_glyph_dsc_t * g_dsc, lv_draw_buf_t * draw_buf) {
    
// }

// lv_font_t lvgl_font(lvgl_interface_t *iface, font_t *font) {
//     lv_font_t lv_font;
//     lv_font.get_glyph_dsc = __get_glyph_dsc;        /* Set a callback to get info about glyphs */
//     lv_font.get_glyph_bitmap = __get_glyph_bitmap;  /* Set a callback to get bitmap of a glyph */
//     lv_font.line_height = font->get_height(font);                       /* The real line height where any text fits */
//     lv_font.base_line = font->get_height(font);                      /* Base line measured from the top of line_height */
//     lv_font.dsc = font;                   /* Store any implementation specific data here */
//     lv_font.user_data = iface;                      /* Optionally some extra user data */
//     return lv_font;
// }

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
    code_t result = CODE_SUCCESS;

    rect2_t rect = {
        .tl = {area->x1, area->y1},
        .br = {area->x2, area->y2}
    };

    if (surface->surface_type == DRAWING_SURFACE_TYPE_FRAMEBUF) {
        frame_buf_t *fb = surface->impl;
        // TODO: is this necessary? ideally the frame_buf and lvgl would be in sync with buffer usage...
        // frame_buf_set_active_buffers(fb, NULL, px_map);
    }
    
    // try_cleanup(surface->draw(surface, &rect, px_map));
    
    // if (lv_display_flush_is_last(disp)) {
    //     // TODO: Handle last flush, inform frame_buf...
    //     if (surface->surface_type == DRAWING_SURFACE_TYPE_FRAMEBUF) {
    //         try_cleanup(frame_buf_write(surface->impl));
    //     }
    // }

cleanup:
    if (result == CODE_IN_PROGRESS) {
        interface->is_draw_pending = true;
        // TODO: should only subscribe to this once at init...
        event_subscribe(&surface->on_draw_completed, __lv_draw_complete_handler, disp);
        lv_display_set_flush_wait_cb(disp, __lv_display_flush_wait_cb);
    } else {
        lv_display_flush_ready(disp);
    }
}

static void __lvgl_managed_display_dispose(lvgl_managed_display_t *display) {
    if (!display) return;

    if (display->bufs_allocd) {
        if (display->draw_bufs[0] != NULL)
            TRY_FREE(display->draw_bufs[0]);
        if (display->draw_bufs[1] != NULL)
            TRY_FREE(display->draw_bufs[1]);
        if (display->draw_bufs[2] != NULL)
            TRY_FREE(display->draw_bufs[2]);
    }

    if (display->lv_display != NULL) {
        lv_display_delete(display->lv_display);
        display->lv_display = NULL;
    }
}

static void __lvgl_interface_dispose(gui_interface_t *base) {
    if (!base || !base->impl) return;
    lvgl_interface_t *interface = base->impl;

    // TODO: do we need to free the draw buffers or does lv_deinit handle that??
    // or should that not be included in the interface dispose at all, since
    // the draw buffers may be managed elsewhere (i.e. frame_bufs)...

#if CFG(GUI_LVGL_MULTI_DISPLAY)
    for (size_t i = 0; i < arraylist_count(&interface->displays); i++) {
        lvgl_managed_display_t *display = arraylist_get(&interface->displays, i);
        __lvgl_managed_display_dispose(display);
    }
#else
    __lvgl_managed_display_dispose(&interface->display);
#endif

    lv_deinit();
    __is_lvgl_initialized = false;
}

code_t lvgl_init(lvgl_interface_t *interface) {
    validate_not_null(interface);
    
    if (!__is_lvgl_initialized) {
        lv_init();
        lv_tick_set_cb(__get_ticks_cb);
        __is_lvgl_initialized = true;
    } else {
        return error(CODE_ALREADY_INITIALIZED, "lvgl is already initialized. to add another display, use lvgl_display_create(), or first dispose the existing interface.");
    }

    // slen_t bd = color_mode_bytes_per_px(surface->color_mode);
    // size2_t res = {
    //     .width = rect2_width(&surface->rect), 
    //     .height = rect2_height(&surface->rect)
    // };

    // len_t full_buf_size = res.width * res.height * bd;

    interface->base.base.dispose = __lvgl_interface_dispose;

    interface->is_draw_pending = false;
    // interface->draw_bufs[0] = draw_bufs[0];
    // interface->draw_bufs[1] = draw_bufs[1];
    // interface->draw_bufs[2] = draw_bufs[2];

    // if (draw_bufs[1] != NULL && draw_bufs[1]->size != draw_bufs[0]->size) {
    //     return error(CODE_INVALID_SIZE, "draw_bufs must have the same size");
    // } else if (draw_bufs[2] != NULL && draw_bufs[2]->size != draw_bufs[0]->size) {
    //     return error(CODE_INVALID_SIZE, "draw_bufs must have the same size");
    // }


    gui_interface_retained_init(&interface->base, GUI_IMPL_LVGL);
    interface->base.impl = interface;

#if CFG(GUI_LVGL_MULTI_DISPLAY)
    // TODO: prealloc based on a DISPLAY_COUNT config?
    arraylist_config_t cfg = ARRAYLIST_CONFIG(
        .init_capacity = 4,
        .item_type = {.size_hint = sizeof(lvgl_managed_display_t), .datatype = DATATYPE_OBJECT },
        .item_init = { .prealloc = false }
    );
    try_fail(arraylist_init(&interface->displays, &cfg));
#else
    // single display mode, no arraylist needed
    interface->display.surface = NULL;
    interface->display.lv_display = NULL;
    interface->display.draw_bufs[0] = NULL;
    interface->display.draw_bufs[1] = NULL;
    interface->display.draw_bufs[2] = NULL;
#endif

    return CODE_SUCCESS;
}

static void __on_rotation_changed(event_args_t *eargs) {
    drawing_surface_t *surface = eargs->sender;
    lv_display_t *lv_display = surface->impl;
    lv_display_set_rotation(lv_display, __rotation_to_lvgl(surface->rotation));
}

code_t lvgl_display_create(lvgl_interface_t *interface, drawing_surface_t *surface, 
    ibuf_t *draw_bufs[3], lvgl_managed_display_t **out_lv_display) {
    if (!__is_lvgl_initialized) {
        return error(CODE_UNINITIALIZED, "lvgl is not initialized, call lvgl_init() first");
    }

#if !CFG(GUI_LVGL_MULTI_DISPLAY)
    if (interface->display.lv_display != NULL) {
        return error(CODE_ALREADY_INITIALIZED, "interface already has a display, remove it first before creating another.");
    }
#endif

    slen_t bd = color_mode_bytes_per_px(surface->color_mode);
    size2_t res = drawing_surface_get_dimensions(surface, true);

    void *bufs[3] = {NULL, NULL, NULL};
    len_t buf_size = 0;
    lvgl_managed_display_t *managed_display = NULL;
    code_t result = CODE_SUCCESS;
#if CFG(GUI_LVGL_MULTI_DISPLAY)
    managed_display = MALLOC(sizeof(lvgl_managed_display_t));
    validate_alloc(managed_display);
    arraylist_add(&interface->displays, managed_display);
    if (interface->active_display == NULL) {
        interface->active_display = managed_display;
    }
#else
    managed_display = &interface->display;
#endif

    if (draw_bufs != NULL && draw_bufs[0] != NULL) {
        // first prefer any explicit draw buffers provided by the caller
        bufs[0] = draw_bufs[0]->buf;
        buf_size = draw_bufs[0]->size;
        if (draw_bufs[1] != NULL) {
            if (draw_bufs[1]->size != buf_size) {
                try_cleanup(error(CODE_INVALID_SIZE, "draw_bufs must have the same size"));
            }
            bufs[1] = draw_bufs[1]->buf;
        }
        if (draw_bufs[2] != NULL) {
            if (draw_bufs[2]->size != buf_size) {
                try_cleanup(error(CODE_INVALID_SIZE, "draw_bufs must have the same size"));
            }
            bufs[2] = draw_bufs[2]->buf;
        }
        managed_display->bufs_allocd = false;
    } else {
        // otherwise, try to infer the draw buffers from the surface type
        if (surface->surface_type == DRAWING_SURFACE_TYPE_FRAMEBUF) {
            // if we're passed a frame_buf, use its draw buffers as the interface's draw buffers
            frame_buf_t *fb = surface->impl;
            bufs[0] = fb->buffers[0]->buf;
            buf_size = fb->buffers[0]->size;

            if (fb->buffers[1] != NULL) {
                if (fb->buffers[1]->size != buf_size) {
                    try_cleanup(error(CODE_INVALID_PARAM, "frame buffer draw buffers have mismatched sizes"));
                }
                bufs[1] = fb->buffers[1]->buf;
            }
            // TODO: third buffer
            managed_display->bufs_allocd = false;
        } else if (surface->surface_type == DRAWING_SURFACE_TYPE_DISPLAY) {
            display_t *disp = surface->impl;
            buf_size = disp->calc_frame_buf_size(disp);
            bufs[0] = MALLOC(buf_size);
            validate_alloc(bufs[0]);
            // TODO: alloc additional buffers by default?
            bufs[1] = MALLOC(buf_size);
            validate_alloc(bufs[1]);
            // TODO: third buffer?
            managed_display->bufs_allocd = true;
        } else {
            try_cleanup(error(CODE_INVALID_PARAM, "unsupported surface type: %d", surface->surface_type));
        }
    }

    len_t full_buf_size = res.width * res.height * bd;
    lv_display_render_mode_t render_mode = buf_size < full_buf_size ? LV_DISPLAY_RENDER_MODE_PARTIAL : LV_DISPLAY_RENDER_MODE_DIRECT;

    lv_display_t *lv_display = lv_display_create(res.width, res.height);
    lv_display_set_color_format(lv_display, __color_mode_to_lvgl(surface->color_mode));
    lv_display_set_buffers(lv_display, bufs[0], bufs[1], buf_size, render_mode);
    lv_display_set_user_data(lv_display, interface);
    lv_display_set_driver_data(lv_display, surface);
    lv_display_set_resolution(lv_display, res.width, res.height);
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

    lv_display_set_flush_cb(lv_display, __lv_display_flush_cb);
    // delete the refresh timer to prevent it from running automatically
    // so we can control refresh in our draw loop
#if !CFG(GUI_LVGL_REFRESH_TIMER)
    lv_display_delete_refr_timer(lv_display);
#endif
    managed_display->lv_display = lv_display;
    managed_display->surface = surface;
    managed_display->draw_bufs[0] = bufs[0];
    managed_display->draw_bufs[1] = bufs[1];
    managed_display->draw_bufs[2] = bufs[2];

    if (out_lv_display != NULL) {
        *out_lv_display = managed_display;
    }
    
    return result;

cleanup:
#if CFG(GUI_LVGL_MULTI_DISPLAY)
    if (managed_display != NULL) {
        __lvgl_managed_display_dispose(managed_display);
        FREE(managed_display);
    }
#endif

    return result;
}

lvgl_managed_display_t *lvgl_display_get_active(lvgl_interface_t *iface) {
#if CFG(GUI_LVGL_MULTI_DISPLAY)
    return iface->active_display;
#else
    return &iface->display;
#endif
}

lv_obj_t *lvgl_screen_get_active(lvgl_interface_t *iface) {
    return lv_display_get_screen_active(lvgl_display_get_active(iface)->lv_display);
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
    return scene->impl;
    // gui_scene_retained_t *retained_scene = (gui_scene_retained_t *)scene->impl;
    // if (retained_scene->impl == NULL) {
    //     error(CODE_NULL_REF, "__get_lvgl_scene: gui_retained_scene->impl is NULL");
    //     return NULL;
    // }
    // return (lvgl_scene_t *)retained_scene->impl;
}

static code_t __gui_scene_enter(gui_scene_t *scene) {
    lvgl_scene_t *self = __get_lvgl_scene(scene);
    validatec(self != NULL, CODE_NULL_REF);

    if (self->on_enter) {
        try_fail(self->on_enter(self));
    }

    lv_obj_t *as = lvgl_screen_get_active(self->iface);
    if (as == NULL) {
        return error(CODE_NULL_REF, "__gui_scene_enter: no active LVGL screen");
    }
    
    if (self->screen == NULL) {
        return error(CODE_NULL_REF, "__gui_scene_enter: scene.screen is NULL");
    }

    if (self->screen != as) {
        lv_screen_load(self->screen);
    }
    
    return CODE_SUCCESS;
}

static code_t __gui_scene_update(gui_scene_t *scene) {
    lvgl_scene_t *self = __get_lvgl_scene(scene);
    validatec(self != NULL, CODE_NULL_REF);

    if (self->on_update) {
        try_fail(self->on_update(self));
    }

    lv_timer_handler();

    return CODE_SUCCESS;
}

static code_t __gui_scene_draw(gui_scene_t *scene) {
    lvgl_scene_t *self = __get_lvgl_scene(scene);
    validate_not_null(self, self->iface);
    
    lv_display_t *lv_display = lv_display_get_default();
    
    if (lv_display == NULL) {
        return error(CODE_NULL_REF, "__gui_scene_draw: no default LVGL display");
    }

    lvgl_managed_display_t *mgd_display = lvgl_display_get_active(self->iface);

    if (mgd_display == NULL) {
        return error(CODE_NULL_REF, "__gui_scene_draw: no active LVGL display set on interface");
    } 

    if (mgd_display->lv_display != lv_display) {
        lv_display_set_default(mgd_display->lv_display);
        lv_display = mgd_display->lv_display;
    }

    if (self->on_draw) {
        try_fail(self->on_draw(self));
    }

#if !CFG(GUI_LVGL_REFRESH_TIMER)
    lv_display_refr_timer(NULL);
#endif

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
    validate_not_null(scene, self, self->iface, self->screen);
    
    // lv_obj_t *al = lv_obj_get_parent(self->screen);
    // lv_obj_t *screen = lvgl_screen_get_active(self->iface);
    // if (screen != lv_obj_get_parent(self->screen)) {
    //     warn("__gui_scene_exit: Active layer's parent is not the active screen");
    // }

    if (self->on_exit != NULL) {
        try_fail(self->on_exit(self));
    }

    // TODO: how to remove a screen from the display without loading another?

    // if (self->screen != NULL) {
    //     lv_obj_t *parent = lv_obj_get_parent(self->screen);
    //     if (parent != NULL) {
    //         lv_obj_set_parent(self->screen, NULL);
    //     } else {
    //         warn("__gui_scene_exit: Active layer has no parent");
    //     }
    // }

    return CODE_SUCCESS;
}

static code_t __gui_scene_dispose(gui_scene_t *scene) {
    lvgl_scene_t *self = __get_lvgl_scene(scene);
    validate_not_null(scene, self, self->iface, self->screen);

    if (self->on_dispose) {
        try_fail(self->on_dispose(self));
    }
    
    if (self->screen != NULL) {
        lv_obj_t *active_screen = lvgl_screen_get_active(self->iface);

        if (active_screen == self->screen) {
            lv_obj_set_parent(self->screen, NULL);
        }
        
        lv_obj_delete(self->screen);
        self->screen = NULL;
    }

    return CODE_SUCCESS;
}

code_t lvgl_scene_init(lvgl_scene_t *self, lvgl_interface_t *iface, char *name, lvgl_scene_config_t *config) {
    validatec(self != NULL && iface != NULL && name != NULL, CODE_NULL_REF);
    
    if (config == NULL) {
        config = &LVGL_SCENE_CONFIG();
    }

    self->screen = lv_obj_create(NULL);

    config->base.on_scene_enter = __gui_scene_enter;
    config->base.on_scene_exit = __gui_scene_exit;
    config->base.on_scene_update = __gui_scene_update;
    config->base.on_scene_draw = __gui_scene_draw;
    config->base.on_scene_handle_input = __gui_scene_handle_input;
    config->base.on_scene_dispose = __gui_scene_dispose;
    config->base.impl = self;

    try_fail(gui_scene_retained_init(&self->base, &iface->base, name, &config->base));

    self->iface = iface;

    self->on_update = config->scene_update_handler;
    self->on_draw = config->scene_draw_handler;
    self->on_enter = config->scene_enter_handler;
    self->on_exit = config->scene_exit_handler;
    self->on_dispose = config->scene_dispose_handler;
    self->handle_input = config->scene_input_handler;

    return CODE_SUCCESS;
}


#endif