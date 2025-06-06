#pragma once

#include "t3/gui/core.h"



#define SLIDER_WIDTH 50
#define SLIDER_TRACK_WIDTH 10
#define SLIDER_KNOB_WIDTH 40
#define SLIDER_KNOB_HEIGHT 30
#define SLIDER_LABEL_HEIGHT 10
#define SLIDER_LABEL_PAD 2
#define SLIDER_DEFAULT_LENGTH 200


typedef struct {
    color_t bg_color;
    gui_border_theme_t border;
    uint8_t size;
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
            uint8_t spacing;
            uint8_t count;
        } lines;
    } knob;
    gui_text_theme_t label_text;
    gui_text_theme_t value_text;
} gui_slider_theme_t;

#define GUI_SLIDER_THEME_DARK \
    .bg_color = GRAYSCALE(30), \
    .border = { .color = GRAYSCALE(150), .thickness = 0 }, \
    .size = 50, \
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
            .spacing = 4, \
            .count = 3, \
        }, \
    }, \
    .label_text = { \
        .font_color = GRAYSCALE(200), \
        .font_size = 16, \
        .font_family = FONT_FAMILY_ROBOTO_REGULAR, \
    }, \
    .value_text = { \
        .font_color = GRAYSCALE(200), \
        .font_size = 16, \
        .font_family = FONT_FAMILY_ROBOTO_REGULAR, \
    }
#define GUI_SLIDER_THEME(_name, ...) CONFIG(gui_slider_theme_t, GUI_SLIDER_THEME_##_name OPT_VARGS(__VA_ARGS__))
#define GUI_SLIDER_THEME_DEFAULT(...) GUI_SLIDER_THEME(DARK OPT_VARGS(__VA_ARGS__))

typedef struct {
    gui_slider_theme_t *theme;
    float value;
    prop_t *value_prop;
    vector2_t range;
    vector2_t step;
    bool is_vertical;
    bool is_inverted;
    char *label_text;
    range_format_style_t value_format;
} gui_slider_t;

typedef struct {
    gui_slider_theme_t *theme;
    pt2_t pos;
    dim_t length;
    datatype_t datatype;
    primitive_value_t value;
    prop_t *value_prop;
    primitive_range_t range;
    primitive_value_t step;
    bool is_vertical;
    bool is_inverted;
    bool draw_value_label;
    bool draw_name_label;
    const char *label_text;
    range_format_style_t value_format;
} gui_slider_params_t;

#define GUI_SLIDER_PARAMS_DEFAULT \
    .theme = NULL, \
    .length = 0, \
    .value = {.f32=0.0f}, \
    .datatype = DATATYPE_FLOAT32, \
    .draw_value_label = true, \
    .draw_name_label = true, \
    .is_vertical = false, \
    .is_inverted = false, \
    .pos = { 0, 0 }, \
    .value_prop = NULL, \
    .range = { .min = {.f32 = 0.0f}, .max = {.f32=1.0f} }, \
    .step = {.f32=0.01f}, \
    .label_text = NULL, \
    .value_format = RANGE_FORMAT_DECIMAL
#define GUI_SLIDER_PARAMS(...) CONFIG(gui_slider_params_t, GUI_SLIDER_PARAMS_DEFAULT OPT_VARGS(__VA_ARGS__))


code_t gui_slider_draw(canvas_t *canvas, gui_slider_params_t *params);
