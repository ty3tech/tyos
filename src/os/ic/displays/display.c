#include "t3/ic/displays/display.h"

static bool __display_caps_false(display_t *self) {
    return false;
}



void display_init(display_t *self, impl_t impl, display_dim_t width, display_dim_t height, 
    color_modes_t supported_color_modes, color_mode_t default_color_mode,
    surface_draw_px_t draw_px, surface_fill_rect_t fill_rect) {
    self->width = width;
    self->height = height;
    self->supported_color_modes = supported_color_modes;
    self->color_mode = default_color_mode;
    self->bitdepth = color_mode_get_bitdepth(default_color_mode);
    self->can_rotate = __display_caps_false;
    self->can_scroll = __display_caps_false;
    self->impl = impl;
    self->io = NULL;
    self->set_rotation = NULL;
    self->buf = NULL;

    drawing_surface_init(&self->surface, (rect2_t) { 
        .tl = { 
            .x = 0, .y = 0 
        }, .br = { 
            .x = width, 
            .y = height 
        }}, self->color_mode, draw_px, fill_rect);
    self->surface.impl = impl;
}

drawing_surface_t *display_get_surface(display_t *self) {
    return &self->surface;
}

drawing_surface_t *display_create_buf(display_t *self);

