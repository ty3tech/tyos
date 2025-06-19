#pragma once


#include "t3/gui/core.h"
#include "t3/gui/theme.h"
#include "t3/gui/color.h"

#if OS_CAPS(GUI_TYUI)

typedef struct {
    // start of the segment in pct, between 0.0 and 1.0
    float start;
    // end of the segment in pct, between 0.0 and 1.0
    float end;
    // if not NULL, the segment will be filled with a gradient
    color_gradient2_t *gradient;
    // if not NULL, fill the segment with multiple colors split across the number of steps
    // steps must be greater than 0 or it will be defaulted to 1 and only use the first color
    color_t *bg_colors;
    color_t *fg_colors;
    // number of colors in the colors array
    slen_t colors_count; 
    // fill the segment with a single solid color
    color_t bg_color;
    color_t fg_color;
    gui_border_theme_t border;
    uint8_t steps;
} tyui_progress_segment_theme_t;
#define TYUI_PROGRESS_SEGMENT_THEME_DARK \
    .start = 0.0f, \
    .end = 1.0f, \
    .gradient = NULL, \
    .bg_colors = NULL, \
    .fg_colors = NULL, \
    .colors_count = 0, \
    .bg_color = COLOR_NONE, \
    .fg_color = COLOR_NONE, \
    .border = { .color = COLOR_NONE, .thickness = 1 }, \
    .steps = 0
#define TYUI_PROGRESS_SEGMENT_THEME(_name, ...) CONFIG(tyui_progress_segment_theme_t, TYUI_PROGRESS_SEGMENT_THEME_##_name OPT_VARGS(__VA_ARGS__))
#define TYUI_PROGRESS_SEGMENT_THEME_DEFAULT(...) TYUI_PROGRESS_SEGMENT_THEME(DARK OPT_VARGS(__VA_ARGS__))

typedef struct {
    color_t bg_color;
    gui_border_theme_t border;
    udim_t size;
    // if not NULL, the progress bar will be filled with segments
    tyui_progress_segment_theme_t *segments;
    slen_t segments_count;
    // if not NULL, the progress bar will be filled with a gradient
    color_gradient2_t *gradient;
    // fill the progress bar with a solid color
    color_t fill_color;
} tyui_progress_theme_t;
#define TYUI_PROGRESS_THEME_DARK \
    .bg_color = GRAYSCALE(30), \
    .border = { .color = RGB(18, 58, 19), .thickness = 1 }, \
    .size = 20, \
    .segments = NULL, \
    .gradient = NULL, \
    .fill_color = RGB(18, 138, 19)
#define TYUI_PROGRESS_THEME(_name, ...) CONFIG(tyui_progress_theme_t, TYUI_PROGRESS_THEME_##_name OPT_VARGS(__VA_ARGS__))
#define TYUI_PROGRESS_THEME_DEFAULT(...) TYUI_PROGRESS_THEME(DARK OPT_VARGS(__VA_ARGS__))

typedef struct {
    tyui_progress_theme_t *theme;
    // the top-left position of the progress bar
    pt2_t pos;
    // current value of the progress bar, between 0.0 and 1.0
    // 0.0 means (min) and 1.0 means (max)
    float value;
    // minimum value, must be less than or equal to max and current value
    float min; 
    // maximum value, must be greater than or equal to min and current value
    float max; 
    // if true, the progress bar will be drawn from bottom to top (or right to left if horizontal)
    bool is_vertical;
    // if true, the progress bar will be drawn from end to start
    bool is_inverted;
    // the length of the progress bar, in pixels. if is_vertical is true, this is the height, 
    // otherwise it's the width
    udim_t length;
}  tyui_progress_params_t;
#define TYUI_PROGRESS_PARAMS_DEFAULT \
    .theme = NULL, \
    .value = 0.0f, \
    .min = 0.0f, \
    .max = 1.0f, \
    .is_vertical = false, \
    .is_inverted = false, \
    .length = 200
#define TYUI_PROGRESS_PARAMS(...) CONFIG(tyui_progress_params_t, TYUI_PROGRESS_PARAMS_DEFAULT OPT_VARGS(__VA_ARGS__))

code_t tyui_progress_draw(canvas_t *canvas, tyui_progress_params_t *params);

#endif
