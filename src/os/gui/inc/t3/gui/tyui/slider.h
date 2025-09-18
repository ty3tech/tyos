#pragma once

#include "t3/gui/core.h"


#if OS_CAPS(GUI_TYUI)

#define SLIDER_WIDTH 50
#define SLIDER_TRACK_WIDTH 10
#define SLIDER_KNOB_WIDTH 40
#define SLIDER_KNOB_HEIGHT 30
#define SLIDER_LABEL_HEIGHT 10
#define SLIDER_LABEL_PAD 2
#define SLIDER_DEFAULT_LENGTH 200

typedef enum {
    TYUI_SLIDER_STATE_NORMAL,
    TYUI_SLIDER_STATE_SELECTED,
    TYUI_SLIDER_STATE_DISABLED,
} tyui_slider_state_t;

// TODO: different states for slider theme? i.e. normal, selected, disabled, etc.?
typedef struct {
    color_t bg_color;
    gui_border_theme_t border;
    struct {
        color_t bg_color;
        gui_border_theme_t border;
        uint8_t width;
    } track;
    struct {
        uint8_t width;
        uint8_t height;
        color_t bg_color;
        gui_border_theme_t border;
        struct {
            color_t color;
            uint8_t thickness;
            // initial offset from the top/left of the knob
            // used to center the lines inside the knob
            // if the slider is vertical, this will be the top offset
            // if the slider is horizontal, this will be the left offset
            uint8_t offset;
            uint8_t spacing;
            uint8_t count;
        } lines;
    } knob;
    gui_text_theme_t name_text;
    gui_text_theme_t value_text;
} tyui_slider_state_theme_t;
#define TYUI_SLIDER_STATE_THEME_DARK \
    .bg_color = GRAYSCALE(30), \
    .border = { .color = GRAYSCALE(150), .thickness = 0 }, \
    .track = { \
        .bg_color = GRAYSCALE(50), \
        .border = { .color = GRAYSCALE(100), .thickness = 1 }, \
        .width = 10, \
    }, \
    .knob = { \
        .width = 20, \
        .height = 20, \
        .bg_color = GRAYSCALE(200), \
        .border = { .color = GRAYSCALE(255), .thickness = 1 }, \
        .lines = { \
            .color = GRAYSCALE(100), \
            .thickness = 1, \
            .offset = 5, \
            .spacing = 4, \
            .count = 3, \
        }, \
    }, \
    .name_text = { \
        .color = GRAYSCALE(200), \
        .font_size = 16, \
        .font_family = FONT_FAMILY_ROBOTO_REGULAR, \
    }, \
    .value_text = { \
        .color = GRAYSCALE(200), \
        .font_size = 16, \
        .font_family = FONT_FAMILY_ROBOTO_REGULAR, \
    }
#define TYUI_SLIDER_STATE_THEME(_name, ...) CONFIG(tyui_slider_state_theme_t, TYUI_SLIDER_STATE_THEME_##_name OPT_VARGS(__VA_ARGS__))
#define TYUI_SLIDER_STATE_THEME_DEFAULT(...) TYUI_SLIDER_STATE_THEME(DARK OPT_VARGS(__VA_ARGS__))

typedef struct {
    uint8_t size;
    tyui_slider_state_theme_t normal;
    tyui_slider_state_theme_t selected;
    tyui_slider_state_theme_t disabled;
} tyui_slider_theme_t;
#define TYUI_SLIDER_THEME_DARK \
    .size = 50, \
    .normal = TYUI_SLIDER_STATE_THEME(DARK), \
    .selected = TYUI_SLIDER_STATE_THEME(DARK), \
    .disabled = TYUI_SLIDER_STATE_THEME(DARK)
#define TYUI_SLIDER_THEME(_name, ...) CONFIG(tyui_slider_theme_t, TYUI_SLIDER_THEME_##_name OPT_VARGS(__VA_ARGS__))
#define TYUI_SLIDER_THEME_DEFAULT(...) TYUI_SLIDER_THEME(DARK OPT_VARGS(__VA_ARGS__))


typedef struct {
    const char *name;
    tyui_slider_theme_t *theme;
    tyui_slider_state_t state;
    pt2_t pos;
    dim_t length;
    datatype_t datatype;
    primitive_value_t value;
#if OS_CAPS(CORE_PROPS)
    prop_t *value_prop;
#endif
    primitive_range_t range;
    primitive_value_t step;
    bool is_vertical;
    bool is_inverted;
    bool draw_value_label;
    bool draw_name_label;
    bool name_label_above;
    bool value_label_above;
    range_format_style_t value_format;
} tyui_slider_params_t;
#if OS_CAPS(CORE_PROPS)
#define __TYUI_SLIDER_PARAMS_PROP_DEFAULTS \
    .value_prop = NULL,
#else
#define __TYUI_SLIDER_PARAMS_PROP_DEFAULTS
#endif
#define TYUI_SLIDER_PARAMS_DEFAULT \
    .name = NULL, \
    .theme = NULL, \
    .state = TYUI_SLIDER_STATE_NORMAL, \
    .theme = NULL, \
    .length = 0, \
    .value = {.f32=0.0f}, \
    .datatype = DATATYPE_FLOAT32, \
    .draw_value_label = true, \
    .draw_name_label = true, \
    .is_vertical = false, \
    .is_inverted = false, \
    .value_label_above = true, \
    .name_label_above = false, \
    .pos = { 0, 0 }, \
    __TYUI_SLIDER_PARAMS_PROP_DEFAULTS \
    .range = { .min = {.f32 = 0.0f}, .max = {.f32=1.0f} }, \
    .step = {.f32=0.01f}, \
    .value_format = RANGE_FORMAT_DECIMAL
#define TYUI_SLIDER_PARAMS(...) CONFIG(tyui_slider_params_t, TYUI_SLIDER_PARAMS_DEFAULT OPT_VARGS(__VA_ARGS__))


code_t tyui_slider_draw(canvas_t *canvas, tyui_slider_params_t *params);

#endif
