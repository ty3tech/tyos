#include "t3/gui/tyui/toggle.h"


#if OS_CAPS(GUI_TYUI)

code_t tyui_toggle_draw(canvas_t *canvas, dim_t x, dim_t y, opt_t value, tyui_toggle_params_t *params) {
    if (params == NULL) {
        params = &TYUI_TOGGLE_PARAMS();
    }
    
    if (params->theme == NULL) {
        params->theme = &TYUI_TOGGLE_THEME_DEFAULT();
    }

    if (!params->is_three_state && opt_is_null(&value)) {
        return error(CODE_INVALID_VALUE, "tyui_toggle_draw: value cannot be null for a two-state toggle");
    }

    color_t color = params->theme->border.color;
    if (opt_is_null(&value) && params->is_three_state) {
        color = params->theme->null_color;
    }
    
    canvas_draw_circle(canvas, x, y,
        params->theme->outer_size / 2,
        color, 
        params->theme->border.thickness);

    if (opt_is_true(&value)) {
        // canvas_fill_circle(canvas, ((item_bounds.pos.x + item_bounds.size.width) - ((gtrpal.gui.theme.inputs.toggle.outer_size / 2) + gtrpal.gui.theme.inputs.toggle.padding)) - ((gtrpal.gui.theme.inputs.toggle.outer_size - gtrpal.gui.theme.inputs.toggle.inner_size) / 2),
        color = params->theme->inner_color;
        if (opt_is_null(&value) && params->is_three_state) {
            color = params->theme->null_color;
        }

        canvas_fill_circle(canvas, x + ((params->theme->outer_size - params->theme->inner_size) / 4) - (params->theme->border.thickness * 2),
            y + ((params->theme->outer_size - params->theme->inner_size) / 4) - (params->theme->border.thickness * 2), 
            params->theme->inner_size / 2, 
            color);
    }

    return CODE_SUCCESS;
}

#endif
