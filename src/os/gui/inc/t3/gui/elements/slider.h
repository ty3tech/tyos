#pragma once



#include "t3/gui/elements.h"
#include "t3/props.h"
#include "t3/io/controls.h"


#if OS_CAPS(GUI_ELEMENTS_SLIDER)

// typedef struct {
//     gui_element_t *elem;
//     gui_container_t base;
//     gui_shape_t knob;
//     gui_shape_t track;
//     gui_shape_t fill;
//     gui_label_t label;
// } gui_slider_t;

// typedef struct {
//     color_t BG;
//     color_t BORDER;
//     color_t KNOB_BG;
//     color_t KNOB_BORDER;
//     color_t TRACK_BG;
//     color_t TRACK_BORDER;
// } slider_color_theme_t;

// typedef struct {
//     container_params_t base;
//     shape_params_t knob;
//     shape_params_t track;
//     shape_params_t fill;
//     label_params_t label;
//     slider_color_theme_t theme;
// } slider_params_t;

// #define SLIDER_COLOR_THEME_DEFAULT \
//     .BG = GRAYSCALE(20), \
//     .BORDER = GRAYSCALE(80), \
//     .KNOB_BG = GRAYSCALE(200), \
//     .KNOB_BORDER = COLOR_WHITE, \
//     .TRACK_BG = RGB(20, 20, 80), \
//     .TRACK_BORDER = GRAYSCALE(180)
// #define SLIDER_COLOR_THEME(...) CONFIG(slider_color_theme_t, SLIDER_COLOR_THEME_DEFAULT OPT_VARGS(__VA_ARGS__))

// #define SLIDER_PARAMS_DEFAULT \
//     .base = CONTAINER_PARAMS(), \
//     .knob = SHAPE_PARAMS(), \
//     .track = SHAPE_PARAMS(), \
//     .fill = SHAPE_PARAMS(), \
//     .label = LABEL_PARAMS(), \
//     .theme = SLIDER_COLOR_THEME()
// #define SLIDER_PARAMS(...) CONFIG(slider_params_t, SLIDER_PARAMS_DEFAULT OPT_VARGS(__VA_ARGS__))



// code_t gui_slider_init(gui_slider_t *slider, slider_params_t *config);

#endif