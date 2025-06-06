#pragma once


#include "t3/core.h"
#include "t3/gui/core.h"
#include "t3/gui/theme.h"
#include "t3/gui/tyui/toggle.h"
#include "t3/gui/tyui/slider.h"


typedef struct {
    gui_theme_t base;
    tyui_toggle_theme_t toggle;
    tyui_slider_theme_t slider;
} tyui_theme_t;
#define TYUI_THEME_DARK \
    .base = GUI_THEME(DARK), \
    .toggle = TYUI_TOGGLE_THEME(DARK), \
    .slider = TYUI_SLIDER_THEME(DARK), 
#define TYUI_THEME(_name, ...) CONFIG(gui_theme_t, TYUI_THEME_##_name OPT_VARGS(__VA_ARGS__))
#define TYUI_THEME_DEFAULT(...) TYUI_THEME(DARK OPT_VARGS(__VA_ARGS__))
