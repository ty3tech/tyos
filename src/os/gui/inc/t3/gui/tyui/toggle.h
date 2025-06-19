#pragma once


#include "t3/core.h"
#include "t3/gui/core.h"
#include "t3/gui/theme.h"


#if OS_CAPS(GUI_TYUI)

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
} tyui_toggle_theme_t;
#define TYUI_TOGGLE_THEME_DARK \
        .padding = 5, \
        .null_color = GRAYSCALE(100), \
        .outer_size = 30, \
        .inner_size = 20, \
        .inner_color = GRAYSCALE(255), \
        .border = { .color = GRAYSCALE(255), .thickness = 1 }
#define TYUI_TOGGLE_THEME(_name, ...) CONFIG(tyui_toggle_theme_t, TYUI_TOGGLE_THEME_##_name OPT_VARGS(__VA_ARGS__))
#define TYUI_TOGGLE_THEME_DEFAULT(...) TYUI_TOGGLE_THEME(DARK OPT_VARGS(__VA_ARGS__))

typedef struct {
    bool is_three_state;
    opt_t value;
    tyui_toggle_theme_t *theme;
} tyui_toggle_params_t;
#define TYUI_TOGGLE_PARAMS_DEFAULT \
        .is_three_state = false, \
        .value = OPT_FALSE, \
        .theme = NULL
#define TYUI_TOGGLE_PARAMS(...) CONFIG(tyui_toggle_params_t, TYUI_TOGGLE_PARAMS_DEFAULT OPT_VARGS(__VA_ARGS__))


code_t tyui_toggle_draw(canvas_t *canvas, dim_t x, dim_t y, opt_t value, tyui_toggle_params_t *params);

#endif
