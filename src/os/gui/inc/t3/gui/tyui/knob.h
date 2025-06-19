#pragma once


#include "t3/gui/core.h"
#include "t3/gui/theme.h"

typedef enum {
    KNOB_POINTER_STYLE_LINE = 0,
    KNOB_POINTER_STYLE_CIRCLE,
    KNOB_POINTER_STYLE_TRIANGLE,
    KNOB_POINTER_STYLE_CUSTOM,
} knob_pointer_style_t;

typedef enum {
    KNOB_EDGE_STYLE_SMOOTH = 0,
    KNOB_EDGE_STYLE_DOTTED,
    KNOB_EDGE_STYLE_DASHED,
    KNOB_EDGE_STYLE_POLYGONAL,
    KNOB_EDGE_STYLE_CUSTOM,
} knob_edge_style_t;

typedef enum {
    TYUI_KNOB_STATE_NORMAL = 0,
    TYUI_KNOB_STATE_SELECTED,
    TYUI_KNOB_STATE_DISABLED,
} tyui_knob_state_t;

typedef enum {
    TYUI_KNOB_TEXT_POSITION_INSIDE = 0,
    TYUI_KNOB_TEXT_POSITION_OUTSIDE,
    TYUI_KNOB_TEXT_POSITION_NONE,
}  tyui_knob_text_position_t;

typedef struct {
    gui_theme_t *theme;
    knob_pointer_style_t pointer_style;
    knob_edge_style_t edge_style;
    tyui_knob_text_position_t text_position;
    gui_border_theme_t border;
    gui_text_theme_t text;
    color_t bg_color;
    color_t pointer_color;
    color_t edge_color;
    dim_t pointer_size; // size of the pointer (if applicable)
    dim_t edge_thickness; // thickness of the edge
} tyui_knob_state_theme_t;

typedef struct {
    spacing_t padding; // padding around the text
    tyui_knob_state_theme_t normal;
    tyui_knob_state_theme_t selected;
    tyui_knob_state_theme_t disabled;
} tyui_knob_theme_t;
#define TYUI_KNOB_THEME_DARK \
    .padding = { .top = 4, .right = 4, .bottom = 4, .left = 4 }, \
    .normal = { \
        .theme = NULL, \
        .pointer_style = KNOB_POINTER_STYLE_LINE, \
        .edge_style = KNOB_EDGE_STYLE_SMOOTH, \
        .text_position = TYUI_KNOB_TEXT_POSITION_INSIDE, \
        .border = { .color = GRAYSCALE(200), .thickness = 1 }, \
        .text = { .color = GRAYSCALE(200), .font_size = 16, .font_family = FONT_FAMILY_ROBOTO_REGULAR }, \
        .bg_color = GRAYSCALE(30), \
        .pointer_color = GRAYSCALE(200), \
        .edge_color = GRAYSCALE(150), \
        .pointer_size = 10, \
        .edge_thickness = 2, \
    }, \
    .selected = { \
        .theme = NULL, \
        .pointer_style = KNOB_POINTER_STYLE_LINE, \
        .edge_style = KNOB_EDGE_STYLE_SMOOTH, \
        .text_position = TYUI_KNOB_TEXT_POSITION_INSIDE, \
        .border = { .color = GRAYSCALE(255), .thickness = 1 }, \
        .text = { .color = GRAYSCALE(255), .font_size = 16, .font_family = FONT_FAMILY_ROBOTO_REGULAR }, \
        .bg_color = GRAYSCALE(50), \
        .pointer_color = GRAYSCALE(255), \
        .edge_color = GRAYSCALE(200), \
        .pointer_size = 10, \
        .edge_thickness = 2, \
    }, \
    .disabled = { \
        .theme = NULL, \
        .pointer_style = KNOB_POINTER_STYLE_LINE, \
        .edge_style = KNOB_EDGE_STYLE_SMOOTH, \
        .text_position = TYUI_KNOB_TEXT_POSITION_INSIDE, \
        .border = { .color = GRAYSCALE(150), .thickness = 1 }, \
        .text = { .color = GRAYSCALE(150), .font_size = 16, .font_family = FONT_FAMILY_ROBOTO_REGULAR }, \
        .bg_color = GRAYSCALE(20), \
        .pointer_color = GRAYSCALE(150), \
        .edge_color = GRAYSCALE(100), \
        .pointer_size = 10, \
        .edge_thickness = 2, \
    }
#define TYUI_KNOB_THEME(_name, ...) CONFIG(tyui_knob_theme_t, TYUI_KNOB_THEME_##_name OPT_VARGS(__VA_ARGS__))
#define TYUI_KNOB_THEME_DEFAULT(...) TYUI_KNOB_THEME(DARK OPT_VARGS(__VA_ARGS__))

typedef struct {
    char *name;
    tyui_knob_theme_t *theme;
    bounds2_t bounds;
    pt2_t center;
    dim_t radius;
    dim_t inner_radius;
    // if edge_style is dotted or dashed, this is the spacing between the dots or dashes
    // if edge_style is polygonal, this is the number of sides of the polygon
    udim_t edge_mark_spacing;
    code_t (*custom_edge_draw)(canvas_t *canvas, bounds2_t *bounds, color_t color, dim_t thickness);
    code_t (*custom_pointer_draw)(canvas_t *canvas, pt2_t center, dim_t radius, color_t color);
    // property to bind the knob value to. if set, the value will be read from this property
    // and the value field will be ignored.
    prop_t *value_prop; 
    // current value of the knob, should be in the range [0, 1]. if value_prop is set,
    // this value will be ignored and the value will be read from the property.
    float value; 
    tyui_knob_state_t state; // current state of the knob
} tyui_knob_params_t;
#define TYUI_KNOB_PARAMS_DEFAULTS \
    .name = NULL, \
    .theme = NULL, \
    .bounds = {0}, \
    .center = {0}, \
    .radius = 0, \
    .inner_radius = 0, \
    .edge_mark_spacing = 0, \
    .custom_edge_draw = NULL, \
    .custom_pointer_draw = NULL, \
    .value_prop = NULL, \
    .value = 0.0f, \
    .state = TYUI_KNOB_STATE_NORMAL
#define TYUI_KNOB_PARAMS(...) CONFIG(tyui_knob_params_t, TYUI_KNOB_PARAMS_DEFAULTS OPT_VARGS(__VA_ARGS__))

code_t tyui_knob_draw(canvas_t *canvas, tyui_knob_params_t *params);
code_t tyui_knob_draw_value(canvas_t *canvas, float value, tyui_knob_params_t *params);