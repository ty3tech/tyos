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

#define MUSIC_STAFF_MIN_SPACE_HEIGHT 10
#define MUSIC_STAFF_BAR_MIN_WIDTH 30
#define MUSIC_STAFF_MAX_CHANNELS 4


typedef struct {
    color_t bg_color;
    gui_text_theme_t symbols;
    gui_line_t lines;
    gui_line_t bars;
    gui_line_t selection_bar;
    gui_text_theme_t text;
    udim_t bar_width;
    udim_t clef_offset;
    udim_t selection_bar_offset;
    udim_t line_spacing;
    udim_t header_height;
    color_t header_bg_color;
    gui_text_theme_t header_text;
    color_t channel_note_colors[MUSIC_STAFF_MAX_CHANNELS];
} tyui_music_staff_theme_t;
#define TYUI_MUSIC_STAFF_THEME_LIGHT \
    .bg_color = GRAYSCALE(255), \
    .symbols = { .color = GRAYSCALE(0), .font_size = 96, .font_family = RESX_FONT_FAMILY_MUSISYNC }, \
    .lines = { .color = GRAYSCALE(0), .thickness = 1, .style = LINE_STYLE_SOLID }, \
    .bars = { .color = GRAYSCALE(0), .thickness = 2, .style = LINE_STYLE_SOLID }, \
    .text = GUI_TEXT_THEME(LIGHT), \
    .bar_width = 2, \
    .clef_offset = 5, \
    .selection_bar_offset = 30, \
    .line_spacing = 4, \
    .header_height = 30, \
    .header_bg_color = GRAYSCALE(240), \
    .header_text = GUI_TEXT_THEME(LIGHT), \
    .channel_note_colors = { RGB(200, 0, 0), RGB(0, 200, 0), RGB(0, 0, 200), RGB(200, 200, 0) }
#define TYUI_MUSIC_STAFF_THEME_DARK \
    .bg_color = GRAYSCALE(20), \
    .symbols = { .color = GRAYSCALE(255), .font_size = 96, .font_family = RESX_FONT_FAMILY_MUSISYNC }, \
    .lines = { .color = GRAYSCALE(200), .thickness = 1, .style = LINE_STYLE_SOLID }, \
    .bars = { .color = GRAYSCALE(220), .thickness = 2, .style = LINE_STYLE_SOLID }, \
    .text = GUI_TEXT_THEME(DARK), \
    .clef_offset = 5, \
    .bar_width = 2, \
    .selection_bar_offset = 30, \
    .line_spacing = 16, \
    .header_height = 30, \
    .header_bg_color = GRAYSCALE(40), \
    .header_text = GUI_TEXT_THEME(DARK), \
    .channel_note_colors = { RGB(80, 0, 0), RGB(0, 80, 0), RGB(0, 0, 80), RGB(80, 80, 0) }
#define TYUI_MUSIC_STAFF_THEME(_name, ...) CONFIG(tyui_music_staff_theme_t, TYUI_MUSIC_STAFF_THEME_##_name OPT_VARGS(__VA_ARGS__))
#define TYUI_MUSIC_STAFF_THEME_DEFAULT(...) TYUI_MUSIC_STAFF_THEME(DARK OPT_VARGS(__VA_ARGS__))

typedef struct {
    tyui_music_staff_theme_t *theme;
    bounds2_t bounds;
    rhythmic_pos_t staff_pos;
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
