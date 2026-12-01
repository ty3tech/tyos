#pragma once


#include "t3/core.h"
#include "t3/gui/color.h"
#include "t3/gui/fonts.h"


#if OS_CAPS(GUI_THEME)

typedef enum {
    COLOR_THEME_BLACK, 
    COLOR_THEME_WHITE, 
    COLOR_THEME_RED, 
    COLOR_THEME_BLUE, 
    COLOR_THEME_DARK,
    COLOR_THEME_CUSTOM
} color_theme_t;


#ifndef CFG_USR_GUI_THEME_DEFAULT
#define CFG_USR_GUI_THEME_DEFAULT DARK
#endif


typedef struct __gui_theme gui_theme_t;


typedef struct {
    color_t BG_COLOR;
    color_t BORDER_COLOR;
    color_t KNOB_BG_COLOR;
    color_t KNOB_BORDER_COLOR;
    color_t KNOB_LINES_COLOR;
    color_t TRACK_BG_COLOR;
    color_t TRACK_BORDER_COLOR;
    color_t LABEL_TEXT_COLOR;
    font_t *LABEL_TEXT_FONT;
    color_t VALUE_TEXT_COLOR;
    font_t *VALUE_TEXT_FONT;
} slider_color_theme_t;

#define SLIDER_COLOR_THEME_DARK \
    .BG_COLOR = GRAYSCALE(20), \
    .BORDER_COLOR = GRAYSCALE(120), \
    .KNOB_BG_COLOR = GRAYSCALE(200), \
    .KNOB_BORDER_COLOR = COLOR_WHITE, \
    .KNOB_LINES_COLOR = GRAYSCALE(40), \
    .TRACK_BG_COLOR = RGB(20, 20, 80), \
    .TRACK_BORDER_COLOR = GRAYSCALE(180), \
    .LABEL_TEXT_COLOR = COLOR_WHITE, \
    .VALUE_TEXT_COLOR = RGB(255, 255, 50)
#define SLIDER_COLOR_THEME(_name, ...) CONFIG(slider_color_theme_t, SLIDER_COLOR_THEME_##_name OPT_VARGS(__VA_ARGS__))
#define SLIDER_COLOR_THEME_DEFAULT(...) SLIDER_COLOR_THEME(DARK OPT_VARGS(__VA_ARGS__))

typedef struct {
    color_t color;
    dim_t thickness;
    // spacing_t thickness; // TODO: support?
} gui_border_theme_t;
#define GUI_BORDER_THEME_DARK \
    .color = GRAYSCALE(120), \
    .thickness = 1
#define GUI_BORDER_THEME_LIGHT \
    .color = GRAYSCALE(140), \
    .thickness = 1
#define GUI_BORDER_THEME_NONE \
    .color = COLOR_NONE, \
    .thickness = 0
#define GUI_BORDER_THEME(_name, ...) CONFIG(gui_border_theme_t, GUI_BORDER_THEME_##_name OPT_VARGS(__VA_ARGS__))
#define GUI_BORDER_THEME_IS_NONE(_theme) \
    ((_theme).color == COLOR_NONE || (_theme).thickness == 0)

typedef struct {
    color_t color;
    font_size_t font_size;
    font_family_id_t font_family;
} gui_text_theme_t;
#define GUI_TEXT_THEME_DARK \
    .color = GRAYSCALE(225), \
    .font_size = 16, \
    .font_family = FONT_FAMILY_ID_DEFAULT
#define GUI_TEXT_THEME_LIGHT \
    .color = GRAYSCALE(30), \
    .font_size = 16, \
    .font_family = FONT_FAMILY_ID_DEFAULT
#define GUI_TEXT_THEME(_name, ...) CONFIG(gui_text_theme_t, GUI_TEXT_THEME_##_name OPT_VARGS(__VA_ARGS__))

//======== GUI_THEME ========//
typedef struct __gui_theme {
    struct {
        color_t bg_color;
        gui_border_theme_t border;
        gui_text_theme_t text;
    } root;
} gui_theme_t;

#define GUI_THEME_DARK \
    .root = { \
        .bg_color = GRAYSCALE(20), \
        .border = GUI_BORDER_THEME(DARK), \
        .text = GUI_TEXT_THEME(DARK) \
    }
#define GUI_THEME_LIGHT \
    .root = { \
        .bg_color = GRAYSCALE(240), \
        .border = GUI_BORDER_THEME(DARK), \
        .text = GUI_TEXT_THEME(DARK) \
    }
#define GUI_THEME(_name, ...) CONFIG(gui_theme_t, GUI_THEME_##_name OPT_VARGS(__VA_ARGS__))
#define GUI_THEME_DEFAULT(...) GUI_THEME(DARK OPT_VARGS(__VA_ARGS__))



font_t *gui_text_theme_find_font(gui_text_theme_t *text_theme);


#endif