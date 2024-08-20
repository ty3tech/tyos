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
    display_bus_interface_t bus_interface, void *bus_impl, io_pin_t *dc, io_pin_t *rst) {
    self->width = width;
    self->height = height;
    self->supported_color_modes = supported_color_modes;
    self->color_mode = default_color_mode;
    self->bitdepth = color_mode_get_bitdepth(default_color_mode);
    self->impl = impl;
    self->set_rotation = NULL;
    self->buf = NULL;
    self->rotation = DISPLAY_ROTATION_0;

    display_bus_init(&self->bus, bus_interface, bus_impl, dc, rst);

    // interface functions
    // self->write_cmd = NULL;
    // self->write_data = NULL;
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
        }}, self->color_mode, display_draw_px, display_fill_rect);
    self->surface.impl = self;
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



static byte_t __px_buf[4] = {0,0,0,0};
static len_t __buf_len;
static len_t __px_cnt;
static len_t __bits_per_px;

code_t display_draw_px(drawing_surface_t *surface, pt1_t x, pt1_t y, color_t color) {
    display_t *self = surface->impl;
    if (x >= rect_width(&surface->rect) || y >= rect_height(&surface->rect)) {
        return CODE_OUT_OF_BOUNDS;
    }

    __buf_len = color_get_bytes(&color, surface->color_mode, &__px_cnt, &__bits_per_px, __px_buf);
        
    self->set_addr_win(self, x, y, 1, 1);
    display_bus_write_data(&self->bus, __px_buf, __buf_len);
    
    return CODE_SUCCESS;
}

code_t display_fill_rect(drawing_surface_t *surface, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color) {
    display_t *self = surface->impl;
    uint8_t hi, lo, i;
    
    // TODO: account for scrolling here? if drawing off-canvas?
    if (w < 1 || h < 1) {
        return CODE_INVALID_SIZE;
    }

    if ((x >= rect_width(&surface->rect)) || (y >= rect_height(&surface->rect)))
        return CODE_OUT_OF_BOUNDS;
    if ((x + (w - 1)) >= rect_width(&surface->rect))  
        w = rect_width(&surface->rect) - x;
    if ((y + (h - 1)) >= rect_height(&surface->rect)) 
        h = rect_height(&surface->rect) - y;

    self->set_addr_win(self, x, y, w, h);
    
    __buf_len = color_get_bytes(&color, surface->color_mode, &__px_cnt, &__bits_per_px, __px_buf);

    display_bus_data_mode(&self->bus);
    display_bus_select(&self->bus, true);

    if (__px_cnt > 1) {
        // some color modes (RGB444) split pixels across bytes, so half of the px is in one bytes,
        // and the other half is in the next meaning we need to make sure we aren't writing too many
        // pxs when writing this type of px data.
        // ex. odd-numbered lengths, fill_rect 23x17 would end up filling 24x18 if we don't stop 
        // writing the px data halfway through it
        // TODO: 
    } else if (__px_cnt == 1) {
        // color modes with 1 px per payload can simply write the number of times requested
        // by the drawing shape/area
        for (y = h; y > 0; y--) {
            for (x = w; x > 0; x--) {
                display_bus_write_data(&self->bus, __px_buf, __buf_len);
            }
        }
    } else {
        return error(CODE_ERROR, "failed to get color bytes for color %u in color_mode %u", color.color32, surface->color_mode);
    }

    display_bus_select(&self->bus, false);

    return CODE_SUCCESS;
}

code_t display_reset(display_t *self) {
    return display_bus_reset(&self->bus);
}