#include "t3/ic/displays/display.h"


static void __display_caps_false(display_t *self) {
    return false;
}

void drawing_surface_init(drawing_surface_t *self, bounds_t bounds,
    void (*draw_px)(struct __drawing_surface *self, pt1_t x, pt1_t y, color_t color),
    void (*fill_rect)(struct __drawing_surface *self, pt2_t top_left, pt2_t bottom_right, color_t color)) {
    self->bounds = bounds;
    self->impl = NULL;
    self->draw_px = draw_px;
    self->fill_rect = fill_rect;
}

void display_init(display_t *self, impl_t impl, display_dim_t width, display_dim_t height,
    void (*draw_px)(struct __drawing_surface *self, pt1_t x, pt1_t y, color_t color),
    void (*fill_rect)(struct __drawing_surface *self, pt2_t top_left, pt2_t bottom_right, color_t color)) {
    self->width = width;
    self->height = height;
    self->can_rotate = __display_caps_false;
    self->can_scroll = __display_caps_false;
    self->impl = impl;
    self->io = NULL;
    self->set_rotation = NULL;
    self->buf = NULL;

    drawing_surface_init(&self->surface, (bounds_t){ 
        .origin = { 
            .x = 0, .y = 0 
        }, .size = { 
            .width = width, 
            .height = height 
        }}, draw_px, fill_rect);
    self->surface.impl = impl;
}



