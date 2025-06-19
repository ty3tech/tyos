#pragma once

#include "t3/gui/core.h"
#include "t3/gui/theme.h"


#if OS_CAPS(GUI_TYUI)

#define TYUI_BUTTON_CORNER_RADIUS_DEFAULT 4
#define TYUI_BUTTON_WIDTH_DEFAULT 100
#define TYUI_BUTTON_HEIGHT_DEFAULT 40


typedef enum {
    TYUI_BUTTON_STATE_NORMAL,
    TYUI_BUTTON_STATE_PRESSED,
    TYUI_BUTTON_STATE_SELECTED,
    TYUI_BUTTON_STATE_DISABLED,
} tyui_button_state_t;

typedef struct {
    gui_border_theme_t border;
    color_t bg;
    gui_text_theme_t text;
} tyui_button_state_theme_t;

typedef struct {
    uint8_t corner_radius;
    uint8_t padding; // padding around the text
    tyui_button_state_theme_t normal;
    tyui_button_state_theme_t pressed;
    tyui_button_state_theme_t selected;
    tyui_button_state_theme_t disabled;
} tyui_button_theme_t;

#define TYUI_BUTTON_THEME_DARK \
    .corner_radius = TYUI_BUTTON_CORNER_RADIUS_DEFAULT, \
    .padding = 8, \
    .normal = { \
        .border = { .color = GRAYSCALE(200), .thickness = 1 }, \
        .bg = GRAYSCALE(30), \
        .text = { .color = GRAYSCALE(200), .font_size = 16, .font_family = FONT_FAMILY_ROBOTO_REGULAR }, \
    }, \
    .pressed = { \
        .border = { .color = GRAYSCALE(255), .thickness = 1 }, \
        .bg = GRAYSCALE(50), \
        .text = { .color = GRAYSCALE(255), .font_size = 16, .font_family = FONT_FAMILY_ROBOTO_REGULAR }, \
    }, \
    .selected = { \
        .border = { .color = GRAYSCALE(255), .thickness = 1 }, \
        .bg = GRAYSCALE(70), \
        .text = { .color = GRAYSCALE(255), .font_size = 16, .font_family = FONT_FAMILY_ROBOTO_REGULAR }, \
    }, \
    .disabled = { \
        .border = { .color = GRAYSCALE(150), .thickness = 1 }, \
        .bg = GRAYSCALE(20), \
        .text = { .color = GRAYSCALE(150), .font_size = 16, .font_family = FONT_FAMILY_ROBOTO_REGULAR }, \
    }
#define TYUI_BUTTON_THEME_DANGER \
    .corner_radius = TYUI_BUTTON_CORNER_RADIUS_DEFAULT, \
    .padding = 8, \
    .normal = { \
        .border = { .color = COLOR_RED, .thickness = 1 }, \
        .bg = COLOR_DARKEN(COLOR_RED, 30), \
        .text = { .color = COLOR_WHITE, .font_size = 16, .font_family = FONT_FAMILY_ROBOTO_REGULAR }, \
    }, \
    .pressed = { \
        .border = { .color = COLOR_DARKEN(COLOR_RED, 60), .thickness = 1 }, \
        .bg = COLOR_RED, \
        .text = { .color = COLOR_WHITE, .font_size = 16, .font_family = FONT_FAMILY_ROBOTO_REGULAR }, \
    }, \
    .selected = { \
        .border = { .color = COLOR_LIGHTEN(COLOR_RED, 40), .thickness = 1 }, \
        .bg = COLOR_LIGHTEN(COLOR_RED, 80), \
        .text = { .color = COLOR_WHITE, .font_size = 16, .font_family = FONT_FAMILY_ROBOTO_REGULAR }, \
    }, \
    .disabled = { \
        .border = { .color = GRAYSCALE(150), .thickness = 1 }, \
        .bg = GRAYSCALE(20), \
        .text = { .color = GRAYSCALE(150), .font_size = 16, .font_family = FONT_FAMILY_ROBOTO_REGULAR }, \
    }
#define TYUI_BUTTON_THEME(_name, ...) CONFIG(tyui_button_theme_t, TYUI_BUTTON_THEME_##_name OPT_VARGS(__VA_ARGS__))
#define TYUI_BUTTON_THEME_DEFAULT(...) TYUI_BUTTON_THEME(DARK OPT_VARGS(__VA_ARGS__))

typedef void (*tyui_button_action_handler_t)(uint32_t btn_id, void *user_data);

typedef struct {
    uint32_t id;
    tyui_button_theme_t *theme;
    char *text;
    tyui_button_state_t state;
    bounds2_t bounds;
    tyui_button_action_handler_t on_press;
    tyui_button_action_handler_t on_release;
    tyui_button_action_handler_t on_click;
    void *user_data;
} tyui_button_params_t;
#define TYUI_BUTTON_PARAMS_DEFAULTS \
    .id = 0, \
    .theme = NULL, \
    .text = NULL, \
    .state = TYUI_BUTTON_STATE_NORMAL, \
    .bounds = {0}, \
    .on_press = NULL, \
    .on_release = NULL, \
    .on_click = NULL, \
    .user_data = NULL
#define TYUI_BUTTON_PARAMS(...) CONFIG(tyui_button_params_t, TYUI_BUTTON_PARAMS_DEFAULTS OPT_VARGS(__VA_ARGS__))


code_t tyui_button_draw(canvas_t *canvas, tyui_button_params_t *params);

#endif
