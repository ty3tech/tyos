#include "t3/gui/drawing.h"


#if OS_CAPS(GUI_DRAWING)


code_t drawing_surface_init(drawing_surface_t *self, drawing_surface_type_t surface_type, 
    rect2_t *rect, drawing_surface_config_t *config) {
    validatec(self != NULL && rect != NULL, CODE_NULL_REF);
    validatec(surface_type != DRAWING_SURFACE_TYPE_NONE, CODE_INVALID_PARAM);

    if (config == NULL) {
        config = &DRAWING_SURFACE_CONFIG();
    }

    self->surface_type = surface_type;
    self->rotation = DRAWING_SURFACE_ROTATION_0;
    self->rect = *rect;
    self->native_rect = *rect;
    self->color_mode = config->color_mode;
    self->alpha_compositing_op = config->alpha_compositing_op;
    self->draw_px = config->draw_px;
    self->draw_px_alpha = config->draw_px_alpha;
    self->fill_rect = config->fill_rect;
    self->draw = config->draw;
    self->wrap_text = config->wrap_text;
    self->impl = config->impl;

#if OS_CAPS(CORE_EVENTS)
    event_init(&self->on_draw_completed);
    event_init(&self->on_rotation_changed);
#else
    self->on_draw_completed = config->on_draw_completed;
#endif

    if (config->rotation != DRAWING_SURFACE_ROTATION_0) {
        try_fail(drawing_surface_rotate(self, config->rotation));
    }

    return CODE_SUCCESS;
}

// DRAWING_SURFACE
// void drawing_surface_init(drawing_surface_t *self, rect2_t rect, 
//     color_mode_t color_mode, alpha_compositing_t alpha_compositing_op,
//     code_t (*draw_px)(drawing_surface_t *self, pt1_t x, pt1_t y, color_t color),
//     code_t (*draw_px_alpha)(drawing_surface_t *self, pt1_t x, pt1_t y, color_t color, uint8_t alpha),
//     code_t (*fill_rect)(drawing_surface_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color),
//     code_t (*draw)(drawing_surface_t *self, rect2_t *area, byte_t *px_map)) {
//     self->rect = rect;
//     self->color_mode = color_mode;
//     self->alpha_compositing_op = alpha_compositing_op;
//     self->impl = NULL;
//     self->draw_px = draw_px;
//     self->draw_px_alpha = draw_px_alpha;
//     self->fill_rect = fill_rect;
//     self->draw = draw;

// #if OS_CAPS(CORE_EVENTS)
//     event_init(&self->on_draw_completed);
// #endif
// }


void drawing_surface_set_wrap(drawing_surface_t *self, text_wrap_t wrap_text) {
    self->wrap_text = wrap_text;
    // Update the texture wrapping mode in the drawing surface implementation
    // Example: self->texture_wrapping_mode = text_wrap? GL_REPEAT : GL_CLAMP_TO_EDGE;
}

code_t drawing_surface_rotate(drawing_surface_t *self, drawing_surface_rotation_t rotation) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(rotation == DRAWING_SURFACE_ROTATION_0 || rotation == DRAWING_SURFACE_ROTATION_90 ||
        rotation == DRAWING_SURFACE_ROTATION_180 || rotation == DRAWING_SURFACE_ROTATION_270, CODE_INVALID_PARAM);

    self->rotation = rotation;

    // always worked out from the native rect, so the swap happens once however many
    // times and in whatever order rotations are set
    if (rotation == DRAWING_SURFACE_ROTATION_90 || rotation == DRAWING_SURFACE_ROTATION_270) {
        // rect2 takes two corners: same origin with x and y swapped, width and height swapped
        self->rect = rect2(self->native_rect.tl.y, self->native_rect.tl.x,
            self->native_rect.tl.y + rect2_height(&self->native_rect),
            self->native_rect.tl.x + rect2_width(&self->native_rect));
    } else {
        self->rect = self->native_rect;
    }

#if OS_CAPS(CORE_EVENTS)
    event_emit(&self->on_rotation_changed, self, &rotation);
#endif

    return CODE_SUCCESS;
}

bounds2_t drawing_surface_get_bounds(drawing_surface_t *self, anchor_t anchor, bool rotate) {
    rect2_t rect = drawing_surface_get_rect(self, rotate);
    return rect2_to_bounds2(&rect, anchor);
}

rect2_t drawing_surface_get_rect(drawing_surface_t *self, bool rotate) {
    return rotate ? self->rect : self->native_rect;
}

size2_t drawing_surface_get_dimensions(drawing_surface_t *self, bool rotate) {
    rect2_t *rect = rotate ? &self->rect : &self->native_rect;
    return (size2_t){ .width = rect2_width(rect), .height = rect2_height(rect) };
}

code_t drawing_surface_async_draw_completed(drawing_surface_t *self) {
#if OS_CAPS(CORE_EVENTS)
    event_emit(&self->on_draw_completed, self, NULL);
#else
    if (self->on_draw_completed != NULL) {
        self->on_draw_completed(self);
    }
#endif
    return CODE_SUCCESS;
}


#endif