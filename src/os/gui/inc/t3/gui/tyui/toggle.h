#pragma once


#include "t3/core.h"
#include "t3/gui/core.h"
#include "t3/gui/theme.h"


typedef struct {
    // outer circle size (radius * 2)
    dim_t outer_size;
    // inner circle size (radius * 2)
    dim_t inner_size;
    color_t inner_color;
    // color when the toggle is in a three-state mode and null is selected
    color_t null_color;
    dim_t padding;
    gui_border_theme_t border;
} gui_toggle_theme_t;
#define GUI_TOGGLE_THEME_DARK \
        .outer_size = 30, \
        .inner_size = 20, \
        .inner_color = GRAYSCALE(255), \
        .border = { .color = GRAYSCALE(255), .thickness = 1 }
#define GUI_TOGGLE_THEME(_name, ...) CONFIG(gui_toggle_theme_t, GUI_TOGGLE_THEME_##_name OPT_VARGS(__VA_ARGS__))
#define GUI_TOGGLE_THEME_DEFAULT(...) GUI_TOGGLE_THEME(DARK OPT_VARGS(__VA_ARGS__))

typedef struct {
    bool is_three_state;
    opt_t value;
    gui_toggle_theme_t *theme;
} gui_toggle_params_t;
#define GUI_TOGGLE_PARAMS_DEFAULT \
        .is_three_state = false, \
        .value = OPT_FALSE, \
        .theme = NULL
#define GUI_TOGGLE_PARAMS(...) CONFIG(gui_toggle_params_t, GUI_TOGGLE_PARAMS_DEFAULT OPT_VARGS(__VA_ARGS__))


code_t gui_toggle_draw(canvas_t *canvas, dim_t x, dim_t y, opt_t value, gui_toggle_params_t *params);
