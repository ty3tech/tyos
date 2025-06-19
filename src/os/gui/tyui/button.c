#include "t3/gui/tyui/button.h"


#if OS_CAPS(GUI_TYUI)

code_t tyui_button_draw(canvas_t *canvas, tyui_button_params_t *params) {
    if (canvas == NULL || params == NULL || params->theme == NULL) {
        return error(CODE_NULL_REF, "tyui_button_draw: canvas or params or params->theme is NULL");
    }

    // Draw the button background
    tyui_button_state_theme_t *state_theme = NULL;
    switch (params->state) {
        case TYUI_BUTTON_STATE_PRESSED:
            state_theme = &params->theme->pressed;
            break;
        case TYUI_BUTTON_STATE_SELECTED:
            state_theme = &params->theme->selected;
            break;
        case TYUI_BUTTON_STATE_DISABLED:
            state_theme = &params->theme->disabled;
            break;
        default:
            state_theme = &params->theme->normal;
            break;
    }

    font_t *font = NULL;
    if (params->text != NULL) {
        font = gui_text_theme_find_font(&state_theme->text);
    }

    if (params->bounds.size.width <= 0 || params->bounds.size.height <= 0) {
        if (params->text != NULL) {
            // calculate the size based on the text and theme
            size2_t text_size = font->measure_text(font, canvas->surface, params->bounds.pos.x, params->bounds.pos.y,
                params->text, state_theme->text.font_size, strlen(params->text));
            params->bounds.size.width = text_size.width + params->theme->padding * 2;
            params->bounds.size.height = text_size.height + params->theme->padding * 2;
            // Adjust the bounds to center the text?
            // params->bounds.pos.x -= params->theme->padding;
            // params->bounds.pos.y -= params->theme->padding;
        } else {
            // If no text is provided, use a default size
            params->bounds.size.width = TYUI_BUTTON_WIDTH_DEFAULT + params->theme->padding * 2; // Default width
            params->bounds.size.height = TYUI_BUTTON_HEIGHT_DEFAULT + params->theme->padding * 2; // Default height
        }
    }

    if (params->theme->corner_radius > 0) {
        // Draw the button background with rounded corners
        canvas_fill_round_rect(canvas, params->bounds.pos.x, params->bounds.pos.y,
            params->bounds.size.width, params->bounds.size.height,
            params->theme->corner_radius, state_theme->bg);
    } else {
        // Draw the button background without rounded corners
        canvas_fill_rect(canvas, params->bounds.pos.x, params->bounds.pos.y,
            params->bounds.size.width, params->bounds.size.height,
            state_theme->bg);
    }

    if (state_theme->border.thickness > 0) {
        if (params->theme->corner_radius > 0) {
            // Draw the button border with rounded corners
            canvas_draw_round_rect(canvas, params->bounds.pos.x, params->bounds.pos.y,
                params->bounds.size.width, params->bounds.size.height,
                params->theme->corner_radius, state_theme->border.color, state_theme->border.thickness);
        } else {
            // Draw the button border without rounded corners
            canvas_draw_rect(canvas, params->bounds.pos.x, params->bounds.pos.y,
                params->bounds.size.width, params->bounds.size.height,
                state_theme->border.color, state_theme->border.thickness);
        }
    }

    // Draw the button text
    if (params->text != NULL) {
        if (font == NULL) {
            font = gui_text_theme_find_font(&state_theme->text);
        }
        if (font == NULL) {
            return error(CODE_NULL_REF, "tyui_button_draw: unable to find a font for the button text");
        }
        size2_t text_size;
        // Draw the text inside the button
        // Adjust the position to account for padding
        canvas_draw_text(canvas, params->bounds.pos.x + params->theme->padding, params->bounds.pos.y + params->theme->padding,
            params->text, state_theme->text.color,
            NULL, font, state_theme->text.font_size, &text_size);
        
        if (text_size.width > params->bounds.size.width - params->theme->padding * 2 ||
            text_size.height > params->bounds.size.height - params->theme->padding * 2) {
            // If the text is too large, we might want to handle it (e.g., truncate or resize)
            // For now, we just log a warning
            warn("tyui_button_draw: text size exceeds button bounds, consider adjusting the theme or text");
        }
    }

    return CODE_SUCCESS;
}

#endif
