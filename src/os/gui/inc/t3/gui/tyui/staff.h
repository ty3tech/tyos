#pragma once

#include "t3/core.h"
#include "t3/gui/color.h"
#include "t3/gui/theme.h"
#include "t3/gui/drawing.h"
#include "t3/gui/canvas.h"
#include "t3/audio/music.h"
#include "t3/audio/staff.h"
#include "t3/gui/tyui/musisync.h"


#if OS_CAPS(AUDIO_STAFF)
#ifndef RESX_FONT_FAMILY_MUSISYNC
#error "RESX_FONT_FAMILY_MUSISYNC must be defined to use tyui_staff_draw"
#endif

#define MUSIC_STAFF_LINE_COUNT 5
#define MUSIC_STAFF_SPACE_COUNT 4


typedef struct {
    color_t bg_color;
    color_t clef_color;
    gui_text_theme_t clef;
    gui_text_theme_t notes;
    gui_line_t lines;
    gui_line_t bars;
    gui_text_theme_t text;
    udim_t bar_width;
    udim_t line_spacing;
} tyui_music_staff_theme_t;
#define TYUI_MUSIC_STAFF_THEME_LIGHT \
    .bg_color = GRAYSCALE(255), \
    .clef_color = GRAYSCALE(0), \
    .lines = { .color = GRAYSCALE(0), .thickness = 1, .style = LINE_STYLE_SOLID }, \
    .bars = { .color = GRAYSCALE(0), .thickness = 2, .style = LINE_STYLE_SOLID }, \
    .text = GUI_TEXT_THEME(LIGHT), \
    .bar_width = 2, \
    .line_spacing = 4
#define TYUI_MUSIC_STAFF_THEME_DARK \
    .bg_color = GRAYSCALE(20), \
    .clef_color = GRAYSCALE(200), \
    .lines = { .color = GRAYSCALE(200), .thickness = 1, .style = LINE_STYLE_SOLID }, \
    .bars = { .color = GRAYSCALE(200), .thickness = 2, .style = LINE_STYLE_SOLID }, \
    .text = GUI_TEXT_THEME(DARK), \
    .bar_width = 2, \
    .line_spacing = 4
#define TYUI_MUSIC_STAFF_THEME(_name, ...) CONFIG(tyui_music_staff_theme_t, TYUI_MUSIC_STAFF_THEME_##_name OPT_VARGS(__VA_ARGS__))
#define TYUI_MUSIC_STAFF_THEME_DEFAULT(...) TYUI_MUSIC_STAFF_THEME(DARK OPT_VARGS(__VA_ARGS__))

typedef struct {
    tyui_music_staff_theme_t *theme;
    ticks_t elapsed;
    bounds2_t bounds;
    rhythmic_pos_t staff_pos;
    udim_t selection_bar_offset;
    bool draw_selection_bar;
    bool highlight_current_bar;
    bool highlight_current_notes;
    bool draw_bars;
    bool always_draw_clef;
    bool number_bars;
} tyui_staff_params_t;
#define TYUI_STAFF_PARAMS_DEFAULT \
    .theme = NULL, \
    .elapsed = 0, \
    .bounds = { .pos = {0, 0}, .size = {0, 0}, .anchor = ANCHOR_TOP_LEFT }, \
    .highlight_current_bar = false, \
    .highlight_current_notes = false, \
    .draw_bars = true, \
    .always_draw_clef = true, \
    .draw_selection_bar = true, \
    .selection_bar_offset = 30
#define TYUI_STAFF_PARAMS(...) CONFIG(tyui_staff_params_t, TYUI_STAFF_PARAMS_DEFAULT OPT_VARGS(__VA_ARGS__))


code_t tyui_staff_draw(canvas_t *canvas, music_staff_t *staff, tyui_staff_params_t *params);

#endif
