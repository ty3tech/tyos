#include "t3/gui/mcu_font.h"


#if OS_CAPS(GUI_MCU_FONTS)

#include "mcufont.h"

typedef struct {
    font_t *font;
    const struct mf_rlefont_s *mf;
    drawing_surface_t *surface;
    color_t color;
    color_t *bg_color;
} mcu_font_state_t;


bool mcu_font_family_can_scale(font_family_t *font_family) {
    return false;
}

bool mcu_font_can_scale(font_t *font) {
    return false;
}

static void __mf_pixel_callback(int16_t x, int16_t y, uint8_t count, uint8_t alpha, void *s) {
    mcu_font_state_t *state = (mcu_font_state_t *)s;
    if (state->surface != NULL) {
        if (alpha) {
            state->surface->draw_px(state->surface, x, y, state->color);
        } else if (state->bg_color != NULL) {
            state->surface->draw_px(state->surface, x, y, *state->bg_color);
        }
    } else {
        error(CODE_NULL_REF, "mcu_font: no surface");
    }
}

static uint8_t __mf_character_callback_t(int16_t x0, int16_t y0, mf_char character, void *s) {
    return mf_render_character(&((mcu_font_state_t *)s)->mf->font, x0, y0, character, __mf_pixel_callback, s);
}

code_t mcu_font_draw_char(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, uint8_t c,
    color_t color, color_t *bg_color, font_size_t font_size) {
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

code_t mcu_font_draw_text(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, const char *text, 
    color_t color, color_t *bg_color, font_size_t font_size, size2_t *out_size) {
    const struct mf_rlefont_s *mf = (const struct mf_rlefont_s *)font->impl;
    mcu_font_state_t state = {
        .font = font,
        .mf = mf,
        .surface = surface,
        .color = color,
        .bg_color = bg_color,
    };
    mf_render_aligned(&mf->font, x, y, MF_ALIGN_LEFT, text, 0, __mf_character_callback_t, &state);
}

size2_t mcu_font_measure_text(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
    const char *text, font_size_t font_size, len_t str_len) {
    const struct mf_rlefont_s *mf = (const struct mf_rlefont_s *)font->impl;
    return (size2_t){
        .height = mf->font.height,
        .width = mf_get_string_width(&mf->font, text, str_len, false)
    };
}

dim_t mcu_font_get_height(font_t *font, font_size_t font_size) {
    struct mf_rlefont_s *mf = (struct mf_rlefont_s *)font->impl;
    return mf->font.height;
}

font_size_t mcu_font_get_size(font_t *font, dim_t height) {
    struct mf_rlefont_s *mf = (struct mf_rlefont_s *)font->impl;
    // TODO: search for the closest font size in this family
    return mf->font.height;
}

#endif