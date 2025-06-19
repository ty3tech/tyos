#include "t3/gui/tyui/messagebox.h"
#include "t3/gui/tyui/button.h"


#if OS_CAPS(GUI_TYUI)

static bool __show_messagebox = false;
static tyui_messagebox_params_t __messagebox_params = {0};

static void __messagebox_hide_handler(tyui_messagebox_action_t action, void *user_data) {
    if (action == TYUI_MESSAGEBOX_ACTION_OK || action == TYUI_MESSAGEBOX_ACTION_CANCEL ||
        action == TYUI_MESSAGEBOX_ACTION_YES || action == TYUI_MESSAGEBOX_ACTION_NO) {
        tyui_messagebox_hide();
    }
}

code_t tyui_messagebox_register_input_handler(gui_engine_t *engine, tyui_messagebox_params_t *params) {
    
}

code_t tyui_messagebox_draw(canvas_t *canvas, tyui_messagebox_params_t *params) {
    if (params == NULL) {
        return error(CODE_NULL_REF, "gui_messagebox_show: params is NULL");
    }

    if (params->theme == NULL) {
        params->theme = &TYUI_MESSAGEBOX_THEME_DEFAULT();
    }

    tyui_messagebox_theme_t *theme = params->theme;

    if (params->bounds.size.width <= 0 || params->bounds.size.height <= 0) {
        size2_t canvas_size = rect2_size(&canvas->surface->rect);
        params->bounds = (bounds2_t){
            .pos = {
                .x = theme->margin,
                .y = theme->margin
            },
            .size = {
                .width = canvas_size.width - (theme->margin * 2),
                .height = canvas_size.height - (theme->margin * 2)
            },
            .anchor = ANCHOR_TOP_LEFT
        };
    }

    if (theme->corner_radius > 0) {
        canvas_fill_round_rect(canvas, params->bounds.pos.x, params->bounds.pos.y, 
            params->bounds.size.width, params->bounds.size.height, theme->corner_radius, 
            theme->bg);
        if (theme->border.thickness > 0) {
            canvas_draw_round_rect(canvas, params->bounds.pos.x, params->bounds.pos.y, 
                params->bounds.size.width, params->bounds.size.height, theme->corner_radius, 
                theme->border.color, theme->border.thickness);
        }
    } else {
        canvas_fill_rect(canvas, params->bounds.pos.x, params->bounds.pos.y, 
            params->bounds.size.width, params->bounds.size.height, theme->bg);
        if (theme->border.thickness > 0) {
            canvas_draw_rect(canvas, params->bounds.pos.x, params->bounds.pos.y, 
                params->bounds.size.width, params->bounds.size.height, theme->border.color, 
                theme->border.thickness);
        }
    }

    if (theme->title.bg != COLOR_TRANSPARENT && theme->title.bg != theme->bg) {
        if (theme->corner_radius > 0) {
            round_rect2_t title_rect = {
                .rect = {
                    .tl = {
                        .x = params->bounds.pos.x,
                        .y = params->bounds.pos.y
                    },
                    .br = {
                        .x = params->bounds.pos.x + params->bounds.size.width,
                        .y = params->bounds.pos.y + theme->title.text.font_size + (theme->padding * 2)
                    }
                },
                .r = {
                    .tl = theme->corner_radius,
                    .tr = theme->corner_radius,
                    .bl = 0,
                    .br = 0
                }
            };
            canvas_fill_round_rect_shape(canvas, &title_rect, theme->title.bg);
            if (theme->title.border.thickness > 0) {
                canvas_draw_round_rect_shape(canvas, &title_rect, theme->title.border.color, 
                    theme->title.border.thickness);
            }
        } else {
            canvas_fill_rect(canvas, params->bounds.pos.x, params->bounds.pos.y, 
                params->bounds.size.width, theme->title.text.font_size + (theme->padding * 2), 
                theme->title.bg);
            if (theme->title.border.thickness > 0) {
                canvas_draw_rect(canvas, params->bounds.pos.x, params->bounds.pos.y, 
                    params->bounds.size.width, theme->title.text.font_size + (theme->padding * 2), 
                    theme->title.border.color, theme->title.border.thickness);
            }
        }
    }

    if (params->title != NULL) {
        canvas_draw_text(canvas, params->bounds.pos.x + theme->padding, 
            params->bounds.pos.y + theme->padding, params->title, 
            theme->title.text.color, NULL, 
            gui_text_theme_find_font(&theme->title.text), 
            theme->title.text.font_size, NULL);
    }

    if (params->message != NULL) {
        canvas_draw_text_bounds(canvas, &(bounds2_t){ 
            .pos = { 
                .x = params->bounds.pos.x + theme->padding,
                .y = params->bounds.pos.y + theme->padding + theme->title.text.font_size + theme->padding
            },
            .size = { 
                .width = params->bounds.size.width - (theme->padding * 2), 
                .height = params->bounds.size.height - (theme->padding * 2) - theme->title.text.font_size - (theme->padding * 2)
            },
            .anchor = ANCHOR_TOP_LEFT
        }, params->message, TEXT_WRAP_WORD, theme->message_text.color, NULL,
            gui_text_theme_find_font(&theme->message_text),
            theme->message_text.font_size, 0);

        // canvas_draw_text(canvas, params->bounds.pos.x + theme->padding, 
        //     params->bounds.pos.y + theme->padding + theme->title.text.font_size + theme->padding, 
        //     params->message, theme->message_text.color, NULL, 
        //     gui_text_theme_find_font(&theme->message_text), 
        //     theme->message_text.font_size, NULL);
    }
    
    tyui_messagebox_btn_t **buttons = params->buttons;
    slen_t btn_count = params->buttons_count;
    tyui_messagebox_btn_t tmp_buttons[4] = {0};

    if (btn_count == 0 || buttons == NULL) {
        // determine default buttons based on action type
        if (has_all_flags(params->actions, TYUI_MESSAGEBOX_ACTION_OK)) {
            tyui_messagebox_btn_t *btn = &tmp_buttons[btn_count++];
            btn->text = "OK";
            btn->action = TYUI_MESSAGEBOX_ACTION_OK;
            btn->handler = params->ok_action != NULL ? params->ok_action : __messagebox_hide_handler;
            btn->theme = &theme->buttons.ok;
            btn->user_data = params->user_data;
        }
        if (has_all_flags(params->actions, TYUI_MESSAGEBOX_ACTION_CANCEL)) {
            tyui_messagebox_btn_t *btn = &tmp_buttons[btn_count++];
            btn->text = "CANCEL";
            btn->action = TYUI_MESSAGEBOX_ACTION_CANCEL;
            btn->handler = params->cancel_action != NULL ? params->cancel_action : __messagebox_hide_handler;
            btn->theme = &theme->buttons.cancel;
            btn->user_data = params->user_data;
        }
        if (has_all_flags(params->actions, TYUI_MESSAGEBOX_ACTION_YES)) {
            tyui_messagebox_btn_t *btn = &tmp_buttons[btn_count++];
            btn->text = "YES";
            btn->action = TYUI_MESSAGEBOX_ACTION_YES;
            btn->handler = params->yes_action != NULL ? params->yes_action : __messagebox_hide_handler;
            btn->theme = &theme->buttons.yes;
            btn->user_data = params->user_data;
        }
        if (has_all_flags(params->actions, TYUI_MESSAGEBOX_ACTION_NO)) {
            tyui_messagebox_btn_t *btn = &tmp_buttons[btn_count++];
            btn->text = "NO";
            btn->action = TYUI_MESSAGEBOX_ACTION_NO;
            btn->handler = params->no_action != NULL ? params->no_action : __messagebox_hide_handler;
            btn->theme = &theme->buttons.no;
            btn->user_data = params->user_data;
        }
        if (has_all_flags(params->actions, TYUI_MESSAGEBOX_ACTION_CUSTOM)) {
            return error(CODE_INVALID_PARAM, 
                "tyui_messagebox_show: custom action type requires buttons to be set");
        }
        if (btn_count > 0) {
            buttons = (tyui_messagebox_btn_t *[4]){&tmp_buttons[0], &tmp_buttons[1], &tmp_buttons[2], &tmp_buttons[3]};
        } else {
            return error(CODE_INVALID_PARAM, "tyui_messagebox_show: invalid action type %d", params->actions);
        }
    }

    if (btn_count > 0 && buttons != NULL) {
        dim_t button_width = (params->bounds.size.width - (theme->padding * 2)) / params->buttons_count;
        dim_t button_height = theme->message_text.font_size + (theme->padding * 2);
        pt1_t button_x = params->bounds.pos.x + theme->padding;
        pt1_t button_y = (params->bounds.pos.y + params->bounds.size.height) - (button_height + theme->padding);

        for (slen_t i = 0; i < btn_count; i++) {
            tyui_messagebox_btn_t *btn = buttons[i];
            if (btn == NULL) continue;

            bounds2_t btn_bounds = {
                .pos = { .x = button_x, .y = button_y },
                .size = { .width = button_width, .height = button_height },
                .anchor = ANCHOR_TOP_LEFT
            };

            tyui_button_state_t btn_state = TYUI_BUTTON_STATE_NORMAL;
            
            if (params->selected_button == i) {
                if (params->button_pressed) {
                    btn_state = TYUI_BUTTON_STATE_PRESSED;

                    // TODO: this is pretty inelegant at the moment, button handlers should be
                    // handled within the button function itself, not here
                    // we need to hook up the handler to the button press
                    btn->handler(btn->action, btn->user_data);
                } else {
                    btn_state = TYUI_BUTTON_STATE_SELECTED;
                }
            }

            tyui_button_draw(canvas, &(tyui_button_params_t){
                .theme = btn->theme ? btn->theme : &theme->buttons.custom,
                .text = btn->text,
                .state = btn_state,
                .bounds = btn_bounds,
                .user_data = btn->user_data
            });

            button_x += button_width;
        }
    } 

    return CODE_SUCCESS;
}

code_t tyui_messagebox_hide() {
    if (__show_messagebox) {
        __show_messagebox = false;
        __messagebox_params = (tyui_messagebox_params_t){0};
        return CODE_SUCCESS;
    } else {
        return CODE_NO_CHANGE;
    }
}

#endif
