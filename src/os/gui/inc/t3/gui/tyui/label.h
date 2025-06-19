#pragma once


#include "t3/core.h"
#include "t3/gui/core.h"
#include "t3/gui/tyui/tyui.h"



typedef struct {
    gui_text_theme_t *theme;
    color_t bg_color;
    bounds2_t bounds;
    text_wrap_t wrap;
    text_align_t align;
}  tyui_label_params_t;
#define TYUI_LABEL_PARAMS_DEFAULT \
    .theme = NULL, \
    .bg_color = COLOR_TRANSPARENT, \
    .bounds = {0}, \
    .wrap = TEXT_WRAP_NONE, \
    .align = TEXT_ALIGN_LEFT
#define TYUI_LABEL_PARAMS(...) CONFIG(tyui_label_params_t, TYUI_LABEL_PARAMS_DEFAULT OPT_VARGS(__VA_ARGS__))


code_t tyui_label_draw(canvas_t *canvas, char *text, tyui_label_params_t *params);