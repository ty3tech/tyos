#include "t3/gui/tyui/staff.h"


#if OS_CAPS(AUDIO_STAFF)
#ifndef RESX_FONT_FAMILY_MUSISYNC
#error "RESX_FONT_FAMILY_MUSISYNC must be defined to use tyui_staff_draw"
#endif

code_t tyui_staff_draw(canvas_t *canvas, music_staff_t *staff, tyui_staff_params_t *params) {
    validate(canvas != NULL);
    validate(staff != NULL);
    validate(params != NULL);
    validate(params->theme != NULL);

    if (params->bounds.size.width <= 0 || params->bounds.size.height <= 0) {
        return error(CODE_INVALID_SIZE, "tyui_staff_draw: bounds size is invalid");
    }

    bounds2_t *bounds = &params->bounds;
    index_t current_measure = music_staff_get_measure_at(staff, params->elapsed);

    if (current_measure < 0 || current_measure >= staff->measure_count) {
        return error(CODE_INDEX_OUT_OF_RANGE, "current_measure is out of range");
    }
    
    tyui_music_staff_theme_t *theme = params->theme;
    if (theme == NULL) {
        theme = &TYUI_MUSIC_STAFF_THEME_DEFAULT();
    }

    if (theme->bg_color != COLOR_NONE) {
        canvas_fill_bounds(canvas, &params->bounds, theme->bg_color);
    }

    for (slen_t iline = 0; iline < MUSIC_STAFF_LINE_COUNT; iline++) {
        pt2_t line_start = {
            .x = bounds->pos.x,
            .y = bounds->pos.y + (bounds->size.height / 2) + (iline * theme->line_spacing) - (theme->lines.thickness / 2)
        };
        pt2_t line_end = {
            .x = bounds->pos.x + bounds->size.width,
            .y = line_start.y
        };
        canvas_draw_line(canvas, line_start.x, line_start.y, line_end.x, line_end.y, theme->lines.color, theme->lines.thickness);
    }

    if (current_measure == 0 || params->always_draw_clef) {
        // TODO: draw clef symbol
        musisync_symbol_t clef = musisync_symbol_from_clef(staff->clef);
        pt2_t clef_pos = {
            .x = bounds->pos.x + 5,
            .y = bounds->pos.y + 0
        };

        tyui_draw_musisync_symbol(canvas, clef, clef_pos, theme->clef_color, theme->clef.font_size);
    }

    udim_t offset = params->selection_bar_offset;

    // ticks_t ticks_offset = staff->timeline.base->rhythm->bar_duration * params->staff_pos.bar;
    

    return CODE_SUCCESS;
}

#endif
