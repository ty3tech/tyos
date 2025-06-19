#include "t3/gui/tyui/slider.h"


#if OS_CAPS(GUI_TYUI)

static char __value_label_buf[12] = {0};

static code_t __gui_slider_draw_horizontal(canvas_t *canvas, tyui_slider_params_t *params, tyui_slider_state_theme_t *theme) {
    bounds2_t bounds = BOUNDS2(params->pos.x, params->pos.y, params->length, params->theme->size, ANCHOR_TOP_LEFT);
    bounds2_t b = bounds;
    
    float value;
    if (params->is_inverted) {
        value = primitive_value_lerp(&params->range.max, &params->range.min, &params->value, params->datatype);
    } else {
        value = primitive_value_lerp(&params->range.min, &params->range.max, &params->value, params->datatype);
    }
    
    size2_t value_lbl_size = {0};
    if (params->draw_value_label) {
        // VALUE LABEL
        int text_len = primitive_value_range_format(&params->value, &params->range, params->datatype, 
            params->value_format, __value_label_buf, sizeof(__value_label_buf) / 2);
        // int text_len = vector1_range_format(value, params->range.min.f32, params->range.max.f32, params->value_format, __value_label_buf, sizeof(__value_label_buf) / 2);
        if (text_len >= sizeof(__value_label_buf)) {
            error(CODE_OVERFLOW, "__gui_slider_draw_horizontal: value label buffer overflow");
            __value_label_buf[sizeof(__value_label_buf) - 1] = '\0';
        }
        font_t *value_font = gui_text_theme_find_font(&theme->value_text);
        value_lbl_size = value_font->measure_text(value_font, 
            canvas->surface, b.pos.x, b.pos.y, __value_label_buf, theme->value_text.font_size, 0);

        b.pos.y = bounds.pos.y + SLIDER_LABEL_PAD;
        b.pos.x = bounds.pos.x;
        canvas_draw_text(canvas, b.pos.x, b.pos.y, __value_label_buf, 
            theme->value_text.color, NULL, value_font, theme->value_text.font_size, &value_lbl_size);
    }

    // TRACK
    b.pos.y = b.pos.y + value_lbl_size.height + SLIDER_LABEL_PAD + ((theme->knob.height - theme->track.width) / 2);
    b.pos.x = bounds.pos.x;
    b.size.height = theme->track.width;
    b.size.width = bounds.size.width;
    canvas_fill_rect(canvas, b.pos.x, b.pos.y, b.size.width, b.size.height, 
        theme->track.bg_color);

    // KNOB
    uint8_t knob_half_width = theme->knob.width / 2;
    float knob_x = (b.pos.x + theme->knob.width) + (value * (b.size.width - knob_half_width)) - (theme->knob.width + knob_half_width);
    b.pos.y = b.pos.y - ((theme->knob.height - theme->track.width) / 2);
    b.pos.x = knob_x + theme->knob.lines.offset;
    b.size.height = theme->knob.width;
    b.size.width = theme->knob.height;
    canvas_fill_round_rect(canvas, b.pos.x, b.pos.y, 
        b.size.width, b.size.height, 3, theme->knob.bg_color);
    // KNOB LINES
    for (uint8_t i = 0; i < theme->knob.lines.count; i++) {
        canvas_draw_vline(canvas, b.pos.x + (i * theme->knob.lines.spacing) + 5, b.pos.y + 5, 
            b.size.height - 10, theme->knob.lines.color, theme->knob.lines.thickness);
    }

    size2_t name_lbl_size = {0};
    if (params->draw_name_label) {
        // NAME LABEL
        const char *name_txt = params->name != NULL ? params->name : "slider";
        b.size.width = bounds.size.width - (SLIDER_LABEL_PAD * 2);
        b.size.height = SLIDER_LABEL_HEIGHT;
        font_t *name_font = gui_text_theme_find_font(&theme->name_text);
        b.size.height = name_font->get_height(name_font, theme->name_text.font_size);
        size2_t name_lbl_size = name_font->measure_text(name_font, 
            canvas->surface, 0, 0, name_txt, theme->name_text.font_size, 0);
        b.pos.x = bounds.pos.x;
        if (b.pos.x < 0) {
            // TODO: measure text with either word wrap or truncate
            b.pos.x = 0;
        }
        b.pos.y = (bounds.pos.y + bounds.size.height) - (name_lbl_size.height + SLIDER_LABEL_PAD) + (theme->knob.height / 2);
        canvas_draw_text(canvas, b.pos.x, b.pos.y, name_txt, 
            theme->name_text.color, NULL, name_font, theme->name_text.font_size, &name_lbl_size);
    }

    if (theme->border.thickness > 0) {
        canvas_draw_rect(canvas, bounds.pos.x, bounds.pos.y, 
            bounds.size.width, bounds.size.height, theme->border.color, theme->border.thickness);
        
        // canvas_draw_vline(canvas, bounds.pos.x + bounds.size.width, bounds.pos.y, 
        //     bounds.size.height, theme->border.color, theme->border.thickness);
    }

    return CODE_SUCCESS;
}

static code_t __gui_slider_draw_vertical(canvas_t *canvas, tyui_slider_params_t *params, tyui_slider_state_theme_t *theme) {
    bounds2_t bounds = BOUNDS2(params->pos.x, params->pos.y, params->theme->size, params->length, ANCHOR_TOP_LEFT);
    bounds2_t b = bounds;
    udim_t center_x = bounds.pos.x + (bounds.size.width / 2);
    
    float value;
    if (params->is_inverted) {
        value = primitive_value_lerp(&params->range.max, &params->range.min, &params->value, params->datatype);
    } else {
        value = primitive_value_lerp(&params->range.min, &params->range.max, &params->value, params->datatype);
    }

    if (theme->bg_color != COLOR_NONE) {
        canvas_fill_rect(canvas, bounds.pos.x, bounds.pos.y, 
            bounds.size.width, bounds.size.height, theme->bg_color);
    }

    size2_t value_lbl_size = {0};
    if (params->draw_value_label) {
        // VALUE LABEL
        int text_len = primitive_value_range_format(&params->value, &params->range, params->datatype, 
            params->value_format, __value_label_buf, sizeof(__value_label_buf) / 2);
        // int text_len = vector1_range_format(value, params->range.min.f32, params->range.max.f32, params->value_format, __value_label_buf, sizeof(__value_label_buf) / 2);
        if (text_len >= sizeof(__value_label_buf)) {
            error(CODE_OVERFLOW, "__gui_slider_draw_vertical: value label buffer overflow");
            __value_label_buf[sizeof(__value_label_buf) - 1] = '\0';
        }
        font_t *value_font = gui_text_theme_find_font(&theme->value_text);
        value_lbl_size = value_font->measure_text(value_font, 
            canvas->surface, b.pos.x, b.pos.y, __value_label_buf, theme->value_text.font_size, 0);

        b.pos.y = bounds.pos.y + SLIDER_LABEL_PAD;
        b.pos.x = (bounds.pos.x + (bounds.size.width / 2)) - (value_lbl_size.width / 2);
        canvas_draw_text(canvas, b.pos.x, b.pos.y, __value_label_buf, 
            theme->value_text.color, NULL, value_font, theme->value_text.font_size, &value_lbl_size);
    }

    // TODO: handle value label above/below the track

    size2_t name_lbl_size = {0};
    if (params->draw_name_label) {
        // NAME LABEL
        const char *name_txt = params->name != NULL ? params->name : "slider";
        b.size.width = bounds.size.width - (SLIDER_LABEL_PAD * 2);
        b.size.height = SLIDER_LABEL_HEIGHT;
        font_t *name_font = gui_text_theme_find_font(&theme->name_text);
        b.size.height = name_font->get_height(name_font, theme->name_text.font_size);
        name_lbl_size = name_font->measure_text(name_font, 
            canvas->surface, 0, 0, name_txt, theme->name_text.font_size, 0);
        b.pos.x = (bounds.pos.x + (bounds.size.width / 2)) - (name_lbl_size.width / 2);
        if (b.pos.x < 0) {
            // TODO: measure text with either word wrap or truncate
            b.pos.x = 0;
        }
        b.pos.y = (bounds.pos.y + bounds.size.height) - (name_lbl_size.height + SLIDER_LABEL_PAD);
        canvas_draw_text(canvas, b.pos.x, b.pos.y, name_txt, 
            theme->name_text.color, NULL, name_font, theme->name_text.font_size, &name_lbl_size);
    }

    // TRACK
    b.pos.x = center_x - (theme->track.width / 2);
    b.pos.y = bounds.pos.y + value_lbl_size.height + (SLIDER_LABEL_PAD * 2);
    b.size.width = theme->track.width;
    b.size.height = bounds.size.height - (value_lbl_size.height + name_lbl_size.height + (SLIDER_LABEL_PAD * 2));
    canvas_fill_rect(canvas, b.pos.x, b.pos.y, b.size.width, b.size.height, 
        theme->track.bg_color);

    // KNOB
    float knob_y = (b.pos.y + (b.size.height - theme->knob.height)) - (value * (b.size.height - theme->knob.height));
    b.pos.x = center_x - (theme->knob.width / 2);
    b.pos.y = knob_y + theme->knob.lines.offset;
    b.size.width = theme->knob.width;
    b.size.height = theme->knob.height;
    canvas_fill_round_rect(canvas, b.pos.x, b.pos.y, 
        b.size.width, b.size.height, 3, theme->knob.bg_color);
    // KNOB LINES
    for (uint8_t i = 0; i < theme->knob.lines.count; i++) {
        canvas_draw_hline(canvas, b.pos.x + 5, b.pos.y + (i * theme->knob.lines.spacing) + 5, 
            b.size.width - 10, theme->knob.lines.color, theme->knob.lines.thickness);
    }
    // canvas_draw_hline(canvas, b.pos.x + 5, b.pos.y + 10, b.size.width - 10, theme->knob.lines.color, theme->knob.lines.thickness);
    // canvas_draw_hline(canvas, b.pos.x + 5, b.pos.y + 15, b.size.width - 10, theme->knob.lines.color, theme->knob.lines.thickness);
    // canvas_draw_hline(canvas, b.pos.x + 5, b.pos.y + 20, b.size.width - 10, theme->knob.lines.color, theme->knob.lines.thickness);

    if (theme->border.thickness > 0) {
        canvas_draw_rect(canvas, bounds.pos.x, bounds.pos.y, 
            bounds.size.width, bounds.size.height, theme->border.color, theme->border.thickness);
        
        // canvas_draw_vline(canvas, bounds.pos.x + bounds.size.width, bounds.pos.y, 
        //     bounds.size.height, theme->border.color, theme->border.thickness);
    }

    return CODE_SUCCESS;
}

code_t tyui_slider_draw(canvas_t *canvas, tyui_slider_params_t *params) {
    validatec(canvas != NULL, CODE_NULL_REF);

    if (params == NULL) {
        params = &TYUI_SLIDER_PARAMS();
    }

    validatecsf(datatype_is_decimal(params->datatype) || 
        datatype_is_int(params->datatype), CODE_INVALID_DATATYPE,
        "tyui_slider_draw: unsupported/non-numeric datatype %i", params->datatype);

    if (params->theme == NULL) {
        params->theme = &TYUI_SLIDER_THEME_DEFAULT();
    }

    if (params->length <= 0) {
        if (params->is_vertical) {
            params->length = rect2_height(&canvas->surface->rect) - (params->pos.y);
        } else {
            params->length = rect2_width(&canvas->surface->rect) - (params->pos.x);
        }
    }

    tyui_slider_theme_t *theme = params->theme;
    if (theme == NULL) {
        theme = &TYUI_SLIDER_THEME_DEFAULT();
    }

    tyui_slider_state_theme_t *state_theme;
    if (params->state == TYUI_SLIDER_STATE_NORMAL) {
        state_theme = &theme->normal;
    } else if (params->state == TYUI_SLIDER_STATE_SELECTED) {
        state_theme = &theme->selected;
    } else if (params->state == TYUI_SLIDER_STATE_DISABLED) {
        state_theme = &theme->disabled;
    } else {
        return error(CODE_INVALID_STATE, "tyui_slider_draw: invalid slider state %i", params->state);
    }
    
    if (params->is_vertical) {
        return __gui_slider_draw_vertical(canvas, params, state_theme);
    } else {
        return __gui_slider_draw_horizontal(canvas, params, state_theme);
    }
}

#endif
