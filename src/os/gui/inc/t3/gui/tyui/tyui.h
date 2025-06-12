#pragma once


#include "t3/core.h"
#include "t3/gui/core.h"
#include "t3/gui/theme.h"
#include "t3/gui/immediate.h"
#include "t3/gui/tyui/toggle.h"
#include "t3/gui/tyui/slider.h"
#include "t3/gui/tyui/messagebox.h"
#include "t3/gui/tyui/button.h"


typedef struct {
    gui_theme_t base;
    tyui_toggle_theme_t toggle;
    tyui_slider_theme_t slider;
    tyui_messagebox_theme_t messagebox;
    tyui_button_theme_t button;
} tyui_theme_t;
#define TYUI_THEME_DARK \
    .base = GUI_THEME(DARK), \
    .toggle = TYUI_TOGGLE_THEME(DARK), \
    .slider = TYUI_SLIDER_THEME(DARK), \
    .messagebox = TYUI_MESSAGEBOX_THEME(DARK), \
    .button = TYUI_BUTTON_THEME(DARK)
#define TYUI_THEME(_name, ...) CONFIG(tyui_theme_t, TYUI_THEME_##_name OPT_VARGS(__VA_ARGS__))
#define TYUI_THEME_DEFAULT(...) TYUI_THEME(DARK OPT_VARGS(__VA_ARGS__))


typedef struct __tyui_interface {
    gui_interface_immediate_t base;
} tyui_interface_t;

typedef struct {
    gui_scene_immediate_t base;
    tyui_interface_t *iface;
} tyui_scene_t;

