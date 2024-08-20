#include "t3/ic/displays/display.h"
#include "t3/gui/drawing.h"


static bool __display_caps_false(display_t *self) {
    return false;
}

static bool __display_caps_true(display_t *self) {
    return true;
}

const display_caps_t display_caps_false = __display_caps_false;
const display_caps_t display_caps_true = __display_caps_true;


void display_init(display_t *self, impl_t impl, display_dim_t width, display_dim_t height, 
    color_modes_t supported_color_modes, color_mode_t default_color_mode,
    surface_draw_px_t draw_px, surface_fill_rect_t fill_rect) {
    self->width = width;
    self->height = height;
    self->supported_color_modes = supported_color_modes;
    self->color_mode = default_color_mode;
    self->bitdepth = color_mode_get_bitdepth(default_color_mode);
    self->impl = impl;
    self->io = NULL;
    self->set_rotation = NULL;
    self->buf = NULL;
    self->rotation = DISPLAY_ROTATION_0;

    // interface functions
    self->write_cmd = NULL;
    self->write_data = NULL;
    self->set_addr_win = NULL;
    
    self->can_rotate = __display_caps_false;
    self->can_scroll = __display_caps_false;
    self->can_set_backlight = __display_caps_false;
    self->set_backlight = NULL;
    self->set_rotation = NULL;

    self->madctl = (display_madctl_t){0};

    self->win.colstart = 0;
    self->win.rowstart = 0;
    self->win.xstart = 0;
    self->win.ystart = 0;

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


display_madctl_t display_madctl(bool my, bool mx,  bool mv, bool ml, bool rgb, bool mh) {
    return (display_madctl_t){
        .my = my,
        .mx = mx,
        .mv = mv,
        .ml = ml,
        .rgb = rgb,
        .mh = mh,
    };
}