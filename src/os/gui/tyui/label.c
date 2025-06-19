#include "t3/gui/tyui/label.h"



code_t tyui_label_draw(canvas_t *canvas, char *text, tyui_label_params_t *params) {
    validate(canvas != NULL);
    validate(params != NULL);
    validate(params->theme != NULL);

    if (params->bounds.size.width <= 0 || params->bounds.size.height <= 0) {
        size2_t canvas_size = rect2_size(&canvas->surface->rect);
        params->bounds = (bounds2_t){
            .pos = { .x = 0, .y = 0 },
            .size = { .width = canvas_size.width, .height = canvas_size.height },
            .anchor = ANCHOR_TOP_LEFT
        };
    }

    if (params->bg_color != COLOR_TRANSPARENT) {
        // Draw background
        canvas_fill_rect(canvas, params->bounds.pos.x, params->bounds.pos.y,
            params->bounds.size.width, params->bounds.size.height,
            params->bg_color);
    }

    // TODO: handle text alignment

    if (params->bounds.size.width > 0 && params->bounds.size.height > 0) {
        canvas_draw_text_bounds(canvas, &params->bounds,
            text, params->wrap, params->theme->color, NULL,
            gui_text_theme_find_font(params->theme),
            params->theme->font_size, 0);
    } else {
        canvas_draw_text(canvas, params->bounds.pos.x, params->bounds.pos.y,
            "Label Text", params->theme->color,
            NULL, gui_text_theme_find_font(params->theme),
            params->theme->font_size, NULL);
    }

    return CODE_SUCCESS;
}
