#include "t3/gui/mcu_font.h"


#if OS_CAPS(GUI_MCU_FONTS)

#include "mcufont.h"

typedef struct {
    font_t *font;
    const struct mf_rlefont_s *mf;
    drawing_surface_t *surface;
    color_t color;
    color_t *bg_color;
    pt2_t text_tl;
    dim_t line_spacing;
    // bottom-right corner of the text, for measuring text size
    pt2_t text_br;
} mcu_font_state_t;


static font_t *__get_sized_font(font_t *font, font_size_t font_size) {
    font_t *sized_font = font_family_find_size(font->font_family, font_size);
    return sized_font == NULL ? font : sized_font;
}

bool mcu_font_family_can_scale(font_family_t *font_family) {
    return false;
}

bool mcu_font_can_scale(font_t *font) {
    return false;
}

static const uint8_t *find_glyph(const struct mf_rlefont_s *font, uint16_t character)
{
    unsigned i, index;
    const struct mf_rlefont_char_range_s *range;
    for (i = 0; i < font->char_range_count; i++)
    {
        range = &font->char_ranges[i];
        index = character - range->first_char;
        if (character >= range->first_char && index < range->char_count)
        {
            uint16_t offset = pgm_read_word(range->glyph_offsets + index);
            return &range->glyph_data[offset];
        }
    }

    return 0;
}

void *font_get_glyph(font_t *font, uint16_t character) {
    const struct mf_rlefont_s *mf = (const struct mf_rlefont_s *)font->impl;
    return (void *)find_glyph(mf, character);
}

static void __mf_pixel_callback(int16_t x, int16_t y, uint8_t count, uint8_t alpha, void *s) {
    mcu_font_state_t *state = (mcu_font_state_t *)s;
    // alpha = COLOR_CH_MAX - alpha;
    // alpha = COLOR_CH_MAX;

    // for an outline-like effect, ignore the count value and only draw the first pixel
    // this omits any interior or contiguous pixels.
    // it isn't perfect, but with a little bit of work it could be made to work
    // or it could use a different color for the outline, then fill the interior

    if (alpha == COLOR_CH_MIN) {
        warn("__mf_pixel_callback: got 0 alpha value at x=%d, y=%d", x, y);
        return;
    }

    if (state->surface != NULL) {
        for (uint8_t i = 0; i < count; i++) {
            if (state->bg_color != NULL) {
                state->surface->draw_px(state->surface, x, y, *state->bg_color);
            }

            state->surface->draw_px_alpha(state->surface, x, y, state->color, alpha);

            // this assumes the font is drawn in a left-to-right direction
            // if the font is drawn in a right-to-left, or any other direction, this will need to be adjusted
            x++;

            if (x >= rect2_width(&state->surface->rect)) {
                x = 0;
                y++;
            }
            if (y >= rect2_height(&state->surface->rect)) {
                break;
            }
        }
    } else {
        error(CODE_NULL_REF, "mcu_font: no surface");
    }

    if (x > state->text_br.x) {
        state->text_br.x = x;
    }
    if (y > state->text_br.y) {
        state->text_br.y = y;
    }
}

static uint8_t __mf_character_callback(int16_t x0, int16_t y0, mf_char character, void *s) {
    return mf_render_character(&((mcu_font_state_t *)s)->mf->font, x0, y0, character, __mf_pixel_callback, s);
}

code_t mcu_font_draw_char(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, char c,
    color_t color, color_t *bg_color, font_size_t font_size) {
    return mcu_font_draw_char16(font, surface, x, y, (char16_t)c, color, bg_color, font_size);
}

code_t mcu_font_draw_text(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, const char *text, 
    color_t color, color_t *bg_color, font_size_t font_size, size2_t *out_size) {
    return mcu_font_draw_text16(font, surface, x, y, (const char16_t *)text, color, bg_color, font_size, out_size);
}

static bool __mf_line_callback(mf_str line, uint16_t count, void *s) {
    mcu_font_state_t *state = (mcu_font_state_t *)s;
    size2_t line_size;

    if_try (mcu_font_draw_text(state->font, state->surface, 
        state->text_tl.x, state->text_tl.y, line, state->color, state->bg_color, 
        state->font->get_font_size(state->font, state->mf->font.height), &line_size)) {
        state->text_tl.y += line_size.height + state->line_spacing;
        if (state->text_tl.x + line_size.width > state->text_br.x) {
            state->text_br.x = state->text_tl.x + line_size.width;
        }
        if (state->text_tl.y > state->text_br.y) {
            state->text_br.y = state->text_tl.y;
        }
        return true; // continue processing lines
    } else {
        error(CODE_ERROR, "mcu_font: mf_wordwrap failed to draw line");
        return false; // stop processing lines
    }
    
}

code_t mcu_font_draw_text_bounds(font_t *font, drawing_surface_t *surface, bounds2_t *bounds, const char *text, 
    text_wrap_t wrap, color_t color, color_t *bg_color, font_size_t font_size, dim_t line_spacing) {
    return mcu_font_draw_text_bounds16(font, surface, bounds, (const char16_t *)text, wrap, color, bg_color, font_size, line_spacing);
}

size2_t mcu_font_measure_text(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
        const char *text, font_size_t font_size, len_t str_len) {
    return mcu_font_measure_text16(font, surface, x, y, (const char16_t *)text, font_size, str_len);
}

dim_t mcu_font_get_height(font_t *font, font_size_t font_size) {
    font = __get_sized_font(font, font_size);
    struct mf_rlefont_s *mf = (struct mf_rlefont_s *)font->impl;
    return mf->font.height;
}

font_size_t mcu_font_get_size(font_t *font, dim_t height) {
    struct mf_rlefont_s *mf = (struct mf_rlefont_s *)font->impl;
    // TODO: search for the closest font size in this family
    return mf->font.height;
}

code_t mcu_font_draw_char16(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, char16_t c, 
    color_t color, color_t *bg_color, font_size_t font_size) {
    font = __get_sized_font(font, font_size);
    
    const struct mf_rlefont_s *mf = (const struct mf_rlefont_s *)font->impl;

    mcu_font_state_t state = {
        .font = font,
        .mf = mf,
        .surface = surface,
        .color = color,
        .bg_color = bg_color,
    };
    uint8_t w = mf_render_character(&mf->font, x, y, c, __mf_pixel_callback, &state);
    if (w == 0) {
        return error(CODE_ERROR, "mcu_font: mf_render_character returned 0 width");
    }
    return CODE_SUCCESS;
}

code_t mcu_font_draw_text16(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, const char16_t *text, 
    color_t color, color_t *bg_color, font_size_t font_size, size2_t *out_size) {
    font = __get_sized_font(font, font_size);
    
    const struct mf_rlefont_s *mf = (const struct mf_rlefont_s *)font->impl;

    mcu_font_state_t state = {
        .font = font,
        .mf = mf,
        .surface = surface,
        .color = color,
        .line_spacing = 0,
        .bg_color = bg_color,
        .text_tl = {.x = x, .y = y},
    };
    mf_render_aligned(&mf->font, x, y, MF_ALIGN_LEFT, (const char *)text, 0, __mf_character_callback, &state);
    
    if (out_size != NULL) {
        out_size->width = state.text_br.x - x;
        out_size->height = state.text_br.y - y;
    }
    return CODE_SUCCESS;
}

code_t mcu_font_draw_text_bounds16(font_t *font, drawing_surface_t *surface, bounds2_t *bounds, const char16_t *text, 
    text_wrap_t wrap, color_t color, color_t *bg_color, font_size_t font_size, dim_t line_spacing) {
    font = __get_sized_font(font, font_size);
    
    const struct mf_rlefont_s *mf = (const struct mf_rlefont_s *)font->impl;

    mcu_font_state_t state = {
        .font = font,
        .mf = mf,
        .surface = surface,
        .color = color,
        .bg_color = bg_color,
        .line_spacing = line_spacing,
        .text_tl = bounds->pos,
        .text_br = {
            .x = bounds->pos.x + bounds->size.width,
            .y = bounds->pos.y + bounds->size.height
        }
    };

    mf_wordwrap(&mf->font, bounds->size.width, (const char *)text, __mf_line_callback, &state);
}

size2_t mcu_font_measure_text16(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
        const char16_t *text, font_size_t font_size, len_t str_len) {
    font = __get_sized_font(font, font_size);

    const struct mf_rlefont_s *mf = (const struct mf_rlefont_s *)font->impl;
    return (size2_t){
        .height = mf->font.height,
        .width = mf_get_string_width(&mf->font, (const char *)text, str_len, true)
    };
}

code_t mcu_font_get_char_rect(font_t *font, char16_t c, font_size_t font_size, rect2_t *out_rect) {
    validatec(font != NULL && out_rect != NULL, CODE_NULL_REF);
    font = __get_sized_font(font, font_size);
    validatecsf(font != NULL, CODE_NOT_FOUND, "mcu_font_get_char_bounds: font not found for size %d", font_size);
    
    const struct mf_rlefont_s *mf = (const struct mf_rlefont_s *)font->impl;
    uint8_t top = 0;
    uint8_t right = 0;
    uint8_t bottom = 0;
    uint8_t left = 0;

    mf_character_whitespace(&mf->font, c, &left, &top, &right, &bottom);
    
    out_rect->tl.x = left;
    out_rect->tl.y = top;
    out_rect->br.x = right;
    out_rect->br.y = bottom;
    
    if (size2_is_zero(rect2_size(out_rect))) {
        return CODE_NOT_FOUND;
    }

    return CODE_SUCCESS;
}

code_t mcu_font_get_char_bounds(font_t *font, char16_t c, font_size_t font_size, bounds2_t *out_bounds) {
    validatec(font != NULL && out_bounds != NULL, CODE_NULL_REF);
    font = __get_sized_font(font, font_size);
    validatecsf(font != NULL, CODE_NOT_FOUND, "mcu_font_get_char_bounds: font not found for size %d", font_size);
    
    uint8_t top = 0;
    uint8_t right = 0;
    uint8_t bottom = 0;
    uint8_t left = 0;
    
    const struct mf_rlefont_s *mf = (const struct mf_rlefont_s *)font->impl;
    mf_character_whitespace(&mf->font, c, &left, &top, &right, &bottom);

    *out_bounds = (bounds2_t){
        .pos = (pt2_t){.x = left, .y = top},
        .size = (size2_t){
            .width = mf->font.width - (left + right),
            .height = mf->font.height - (top + bottom)
        }
    };

    if (size2_is_zero(out_bounds->size)) {
        return CODE_NOT_FOUND;
    }
    
    return CODE_SUCCESS;
}

#endif