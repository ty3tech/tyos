#include "t3/gui/drawing.h"


#if OS_CAPS(GUI_DRAWING)


// DRAWING_SURFACE
void drawing_surface_init(drawing_surface_t *self, rect2_t rect, 
    color_mode_t color_mode, alpha_compositing_t alpha_compositing_op,
    code_t (*draw_px)(drawing_surface_t *self, pt1_t x, pt1_t y, color_t color),
    code_t (*draw_px_alpha)(drawing_surface_t *self, pt1_t x, pt1_t y, color_t color, uint8_t alpha),
    code_t (*fill_rect)(drawing_surface_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color)) {
    self->rect = rect;
    self->color_mode = color_mode;
    self->alpha_compositing_op = alpha_compositing_op;
    self->impl = NULL;
    self->draw_px = draw_px;
    self->draw_px_alpha = draw_px_alpha;
    self->fill_rect = fill_rect;
}


void drawing_surface_set_wrap(drawing_surface_t *self, text_wrap_t wrap_text) {
    self->wrap_text = wrap_text;
    // Update the texture wrapping mode in the drawing surface implementation
    // Example: self->texture_wrapping_mode = text_wrap? GL_REPEAT : GL_CLAMP_TO_EDGE;
}

#endif