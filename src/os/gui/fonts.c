#include "t3/gui/fonts.h"
#include "t3/gui/fonts/font_list.h"


#if OS_CAPS(GUI_FONTS)


font_t *default_font = NULL;
#ifdef FONT_COUNT
font_t *fonts[FONT_COUNT + 1];
#else
font_t **fonts = NULL;
#endif

#if OS_CAPS(CORE_EVENTS)
event_t on_default_font_changed;
#endif


font_family_t *font_family_find(font_family_id_t id) {
    if (id >= FONT_FAMILY_COUNT) {
        return NULL;
    }
    return font_family_list[id];
}

// returns the font with the exact given size, or NULL if not found
font_t *font_family_get_size(font_family_t *font_family, font_size_t size) {
    for (int i = 0; i < font_family->font_count; i++) {
        if (font_family->sizes[i] == size) {
            return font_family->fonts[i];
        }
    }
    return NULL;
}

// returns the font with closest size to the given size
// if the size is not found, and the font family can scale, it will scale the font
font_t *font_family_find_size(font_family_t *font_family, font_size_t size) {
    const font_t *closest = font_family_get_size(font_family, size);
    if (closest != NULL) {
        return closest;
    }

    // if we get here, the size is not found
    // check if the font family can scale
    if (font_family->can_scale != NULL && font_family->can_scale(font_family)) {
        // TODO: implement scaling
    }

    // if we get here, the size is not found and the font family cannot scale
    // return the closes size we can find
    font_size_t closest_diff = 0;
    for (int i = 0; i < font_family->font_count; i++) {
        font_size_t diff = abs(font_family->sizes[i] - size);

        if (closest == NULL || closest_diff == 0 || diff < closest_diff) {
            closest = font_family->fonts[i];
            closest_diff = diff;
        }
    }

    if (closest == NULL) {
        closest = font_family->fonts[0];
    }

    return closest;
}




void font_set_default(font_t *font) {
    font_t *old = default_font;
    default_font = font;

#if OS_CAPS(CORE_EVENTS)
    event_emit(&on_default_font_changed, (void *)default_font, (void *)old);
#endif
}

font_t *font_get_default() {
    if (default_font != NULL) {
        return default_font;
    } else if (FONT_DEFAULT != NULL) {
        return FONT_DEFAULT;
    } else if (font_list != NULL && font_list[0] != NULL) {
        return font_list[0];
    } else if (fonts != NULL) {
        return fonts[0];
    }

    error(CODE_NULL_REF, "no default font set and no fonts available");
    return NULL;
}

bool font_caps_true(font_t *font) {
    return true;
}

bool font_caps_false(font_t *font) {
    return false;
}

code_t font_register(font_t *font) {
    if (fonts == NULL) {
        fonts = mem->alloc(sizeof(font_t *) * 2);
        fonts[0] = font;
        fonts[1] = NULL;
    } else {
        int i = 0;
        while (fonts != NULL && fonts[i] != NULL) {
            if (fonts[i] == font) {
                return error(CODE_DUPLICATE, "font_register: font already registered");
            }
            i++;
        }
        fonts[i] = font;
        fonts = mem->realloc(fonts, sizeof(font_t *) * (i + 2));
        fonts[i + 1] = NULL;
    }
    return CODE_SUCCESS;
}

void font_register_handler(void *args) {
    font_register((font_t *)args);
}

font_size_t font_get_fixed_size(font_t *font) {
    if (font->font_family->fixed_size) {
        for (int i = 0; i < font->font_family->font_count; i++) {
            if (font->font_family->fonts[i] == font) {
                return font->font_family->sizes[i];
            }
        }
        
        error(CODE_INVALID_ARGS, "font_get_fixed_size: font %s not found in font family", debug_name_get(font));
    } else {
        error(CODE_INVALID_ARGS, "font_get_fixed_size: font family is not fixed size");
    }

    return FONT_SIZE_INVALID;
}

code_t font_draw_char(font_t *self, drawing_surface_t *surface, pt1_t x, pt1_t y, 
    char c, color_t color, color_t *bg_color, font_size_t font_size) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(surface != NULL, CODE_NULL_REF);

    if (self->draw_char == NULL) {
        return error(CODE_UNIMPLEMENTED, "font_draw_char: font does not support drawing characters");
    }
    
    return self->draw_char(self, surface, x, y, c, color, bg_color, font_size);
}

code_t font_draw_text(font_t *self, drawing_surface_t *surface, pt1_t x, pt1_t y, 
    const char *text, color_t color, color_t *bg_color, font_size_t font_size, size2_t *out_size) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(surface != NULL, CODE_NULL_REF);
    validatec(text != NULL, CODE_NULL_REF);
    if (self->draw_text == NULL) {
        return error(CODE_UNIMPLEMENTED, "font_draw_text: font does not support drawing text");
    }

    return self->draw_text(self, surface, x, y, text, color, bg_color, font_size, out_size);
}

code_t font_draw_text_bounds(font_t *font, drawing_surface_t *surface, bounds2_t *bounds, 
    const char *text, text_wrap_t wrap, color_t color, color_t *bg_color, font_size_t font_size, dim_t line_spacing) {
    validatec(font != NULL, CODE_NULL_REF);
    validatec(surface != NULL, CODE_NULL_REF);
    validatec(bounds != NULL, CODE_NULL_REF);
    validatec(text != NULL, CODE_NULL_REF);
    if (font->draw_text_bounds == NULL) {
        return error(CODE_UNIMPLEMENTED, "font_draw_text_bounds: font does not support drawing text bounds");
    }
    if (bounds->size.width <= 0 || bounds->size.height <= 0) {
        return error(CODE_INVALID_SIZE, "font_draw_text_bounds: bounds size is invalid");
    }
    if (wrap == TEXT_WRAP_NONE) {
        warn("font_draw_text_bounds: wrap is set to TEXT_WRAP_NONE, text will not be wrapped");
        return font_draw_text(font, surface, bounds->pos.x, bounds->pos.y, text, color, bg_color, font_size, NULL);
    }

    return font->draw_text_bounds(font, surface, bounds, text, wrap, color, bg_color, font_size, line_spacing);
}

code_t font_draw_char16(font_t *self, drawing_surface_t *surface, pt1_t x, pt1_t y, 
    char16_t c, color_t color, color_t *bg_color, font_size_t font_size) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(surface != NULL, CODE_NULL_REF);
    if (self->draw_char16 == NULL) {
        return error(CODE_UNIMPLEMENTED, "font_draw_char16: font does not support drawing characters");
    }
    return self->draw_char16(self, surface, x, y, c, color, bg_color, font_size);
}

code_t font_draw_text16(font_t *self, drawing_surface_t *surface, pt1_t x, pt1_t y, 
    const char16_t *text, color_t color, color_t *bg_color, font_size_t font_size, size2_t *out_size) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(surface != NULL, CODE_NULL_REF);
    validatec(text != NULL, CODE_NULL_REF);
    if (self->draw_text16 == NULL) {
        return error(CODE_UNIMPLEMENTED, "font_draw_text16: font does not support drawing text");
    }
    return self->draw_text16(self, surface, x, y, text, color, bg_color, font_size, out_size);
}

code_t font_draw_text_bounds16(font_t *font, drawing_surface_t *surface, bounds2_t *bounds, 
    const char16_t *text, text_wrap_t wrap, color_t color, color_t *bg_color, font_size_t font_size, dim_t line_spacing) {
    validatec(font != NULL, CODE_NULL_REF);
    validatec(surface != NULL, CODE_NULL_REF);
    validatec(bounds != NULL, CODE_NULL_REF);
    validatec(text != NULL, CODE_NULL_REF);
    if (font->draw_text_bounds16 == NULL) {
        return error(CODE_UNIMPLEMENTED, "font_draw_text_bounds16: font does not support drawing text bounds");
    }
    if (bounds->size.width <= 0 || bounds->size.height <= 0) {
        return error(CODE_INVALID_SIZE, "font_draw_text_bounds16: bounds size is invalid");
    }
    if (wrap == TEXT_WRAP_NONE) {
        warn("font_draw_text_bounds16: wrap is set to TEXT_WRAP_NONE, text will not be wrapped");
        return font_draw_text16(font, surface, bounds->pos.x, bounds->pos.y, text, color, bg_color, font_size, NULL);
    }
    return font->draw_text_bounds16(font, surface, bounds, text, wrap, color, bg_color, font_size, line_spacing);
}

size2_t font_measure_char(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
    char c, font_size_t font_size) {
    if (font == NULL || surface == NULL) {
        error(CODE_NULL_REF, "font_measure_char16: font or surface is NULL");
        return SIZE2_ZERO;
    }

    if (font->measure_text == NULL) {
        error(CODE_UNIMPLEMENTED, "font_measure_char16: font does not support measuring characters");
        return SIZE2_ZERO;
    }

    return font->measure_text(font, surface, x, y, &c, font_size, 1);
}

size2_t font_measure_char16(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
    uint16_t c, font_size_t font_size) {
    if (font == NULL || surface == NULL) {
        error(CODE_NULL_REF, "font_measure_char: font or surface is NULL");
        return SIZE2_ZERO;
    }

    if (font->measure_text16 == NULL) {
        error(CODE_UNIMPLEMENTED, "font_measure_char: font does not support measuring characters");
        return SIZE2_ZERO;
    }

    return font->measure_text16(font, surface, x, y, &c, font_size, 1);
}

size2_t font_measure_text(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
    const char *text, font_size_t font_size, len_t str_len) {
    if (font == NULL || surface == NULL || text == NULL) {
        error(CODE_NULL_REF, "font_measure_text: font, surface or text is NULL");
        return SIZE2_ZERO;
    }

    if (font->measure_text == NULL) {
        error(CODE_UNIMPLEMENTED, "font_measure_text: font does not support measuring text");
        return SIZE2_ZERO;
    }

    if (str_len == 0) {
        return SIZE2_ZERO;
    }
    return font->measure_text(font, surface, x, y, text, font_size, str_len);
}
size2_t font_measure_text16(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
    const char16_t *text, font_size_t font_size, len_t str_len) {
        if (font == NULL || surface == NULL || text == NULL) {
        error(CODE_NULL_REF, "font_measure_text: font, surface or text is NULL");
        return SIZE2_ZERO;
    }

    if (font->measure_text16 == NULL) {
        error(CODE_UNIMPLEMENTED, "font_measure_text: font does not support measuring text");
        return SIZE2_ZERO;
    }
    
    if (str_len == 0) {
        return SIZE2_ZERO;
    }
    return font->measure_text16(font, surface, x, y, text, font_size, str_len);
}



#if OS_CAPS(CORE_EVENTS)
static void __init_fonts(void *args) {
    event_init(&on_default_font_changed);
    if (default_font != NULL) {
        event_emit(&on_default_font_changed, (void *)default_font, NULL);
    }
}

STARTUP_TASK(__init_fonts, SET_PRIORITY(PRIORITY_MIN, 10), NULL);
#endif


#endif