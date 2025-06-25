#include "t3/gui/tyui/staff.h"
#include "t3/gui/tyui/label.h"


#if OS_CAPS(AUDIO_STAFF)
#ifndef RESX_FONT_FAMILY_MUSISYNC
#error "RESX_FONT_FAMILY_MUSISYNC must be defined to use tyui_staff_draw"
#endif



// static code_t __draw_symbol(canvas_t *canvas, musisync_symbol_t symbol, pt2_t pos, 
//     color_t color, font_size_t font_size, bounds2_t *bounds) {
//     validate(canvas != NULL);
//     validate(symbol > __MUSISYNC_BEGIN && symbol <= __MUSISYNC_END);
//     validate(bounds != NULL);

//     // draw the symbol at the specified position
//     musisync_symbol_draw(canvas, symbol, pos.x, pos.y, color, font_size);

//     // update the bounds to include the symbol
//     musisync_symbol_bounds(symbol, font_size, bounds);
    
//     return CODE_SUCCESS;
// }

code_t tyui_staff_draw(canvas_t *canvas, music_staff_t *staff, tyui_staff_params_t *params) {
    validate(canvas != NULL);
    validate(staff != NULL);
    validate(params != NULL);



    if (params->bounds.size.width <= 0 || params->bounds.size.height <= 0) {
        return error(CODE_INVALID_SIZE, "tyui_staff_draw: bounds size is invalid");
    }

    // the full bounds of the staff widget, including header, footer and staff
    bounds2_t *bounds = &params->bounds;
    // temp bounds used for drawing the current symbol or shape
    bounds2_t b = *bounds;
    index_t current_measure = staff->timeline.base->pos.bar; // music_staff_get_measure_at(staff, staff->timeline.base->pos.ticks);
    beat_t current_beat = staff->timeline.base->pos.beat;

    if (current_measure < 0 || (staff->measure_count > 0 && current_measure >= staff->measure_count)) {
        return error(CODE_INDEX_OUT_OF_RANGE, "current_measure is out of range");
    }
    
    tyui_music_staff_theme_t *theme = params->theme;
    if (theme == NULL) {
        theme = &TYUI_MUSIC_STAFF_THEME_DEFAULT();
    }

    // draw the header info
    if (theme->header_bg_color != COLOR_NONE) {
        b.size.height = theme->header_height;
        canvas_fill_bounds(canvas, bounds, theme->header_bg_color);
    }

    char header_text[32];
    tyui_label_params_t label_params = TYUI_LABEL_PARAMS(
        .theme = &theme->header_text,
        .bounds = {
            .pos = {
                .x = bounds->pos.x + theme->clef_offset,
                .y = bounds->pos.y + (theme->header_height / 2) - (theme->header_text.font_size / 2)
            },
            .size = {
                .width = bounds->size.width - theme->clef_offset,
                .height = theme->header_height
            },
            .anchor = ANCHOR_TOP_LEFT
        },
        .wrap = TEXT_WRAP_NONE
    );
    snprintf(header_text, sizeof(header_text), "Bar: %d, Beat: %d", staff->timeline.base->pos.bar, staff->timeline.base->pos.beat);
    tyui_label_draw(canvas, header_text, &label_params);

    if (theme->bg_color != COLOR_NONE) {
        b.size.height = params->bounds.size.height - theme->header_height;
        b.pos.y += theme->header_height;
        canvas_fill_bounds(canvas, &b, theme->bg_color);
    }

    bounds2_t bar_symbol_bounds = BOUNDS2_EMPTY;
    musisync_symbol_bounds(MUSISYNC_BAR, theme->symbols.font_size, &bar_symbol_bounds);

    udim_t line_spacing = MAX(theme->line_spacing, MUSIC_STAFF_MIN_SPACE_HEIGHT);
    udim_t staff_height = (theme->lines.thickness * MUSIC_STAFF_LINE_COUNT) + (line_spacing * MUSIC_STAFF_SPACE_COUNT);

    if (bounds->size.height < staff_height) {
        return error(CODE_INVALID_SIZE, "tyui_staff_draw: bounds height is too small for staff");
    }

    // if (staff_height != bar_symbol_bounds.size.height) {
    //     warn("tyui_staff_draw: staff height (%d) does not match bar symbol height (%d), adjusting theme line spacing", 
    //         staff_height, bar_symbol_bounds.size.height);
    // }

    // space above and below the staff, to be used notes that extend beyond the staff lines
    // and padding to center the staff vertically in the bounds
    udim_t staff_padding = (params->bounds.size.height - staff_height) / 2;
    bounds2_t staff_bounds = {
        .pos = {
            .x = bounds->pos.x,
            .y = bounds->pos.y + staff_padding
        },
        .size = {
            .width = bounds->size.width,
            .height = staff_height
        },
        .anchor = ANCHOR_TOP_LEFT
    };
    udim_t staff_center_y = staff_bounds.pos.y + (staff_bounds.size.height / 2);
    bounds2_t symbol_bounds = BOUNDS2_EMPTY;
    
    for (slen_t iline = 0; iline < MUSIC_STAFF_LINE_COUNT; iline++) {
        pt2_t line_start = {
            .x = staff_bounds.pos.x,
            .y = staff_bounds.pos.y + (iline * (line_spacing + theme->lines.thickness)),
        };
        pt2_t line_end = {
            .x = line_start.x + staff_bounds.size.width,
            .y = line_start.y
        };
        canvas_draw_line(canvas, line_start.x, line_start.y, line_end.x, line_end.y, theme->lines.color, theme->lines.thickness);
    }

    // the offset in pixels of the current beat offset in the staff
    dim_t px_offset = 0;

    // this offset is where the "right now" selection bar will be drawn,
    // anything to the right is upcoming, anything to the left is past
    // since we want to see the previous few beats/bar we offset it a bit to the right
    udim_t current_beat_offset = theme->selection_bar_offset;
    dim_t last_bar_x = current_beat_offset;
    // beat_offset is the offset from the "current_beat" of the staff timeline
    beat_t beat_offset = 0;
    
    rhythmic_pos_t search_start;
    rhythmic_pos_t search_end;
    len_t event_count = 16;
    rhythmic_event_t *events[event_count];

    if (staff->timeline.base->pos.bar > 1 && staff->timeline.base->pos.beat ) {
        // if the timeline is not at the beginning, we need to grab a little bit of the previous bar
        // since the "current bar" is not at the far left, you will see some amount of history
        search_start = rhythmic_pos_from_bar_beat(staff->timeline.base->rhythm, staff->timeline.base->pos.bar - 1, 0);
    } else {
        // otherwise, we start at the beginning of the timeline
        search_start = RHYTHMIC_POS_ZERO;
    }

    // start by grabbing the next few bars, this is enough to cover most cases
    // if there is still screen real estate left, we can grab more bars later
    search_end = rhythmic_pos_from_bar_beat(staff->timeline.base->rhythm, search_start.bar + 4, 0);
    
    try_fail(rhythmic_timeline_get_events_between(staff->timeline.base, &search_start, &search_end, 
        events, &event_count, &search_end));

    for (slen_t i = 0; i < event_count; i++) {
        rhythmic_event_t *event = events[i];
        if (event == NULL || !event->is_active) {
            continue;
        }

        switch (event->event_type) {
            case RHYTHMIC_EVENT_TYPE_STAFF:
                music_staff_event_t *staff_event = (music_staff_event_t *)event;
                switch (staff_event->staff_event_type) {
                    case MUSIC_STAFF_EVENT_NOTE:
                        music_staff_note_event_t *note_event = (music_staff_note_event_t *)staff_event;
                        musisync_symbol_t symbol = musisync_symbol_from_staff_note(note_event->note, staff->timeline.base->rhythm);
                        musisync_symbol_bounds(symbol, theme->symbols.font_size, &symbol_bounds);

                        
                        break;
                    default:
                        // handle other staff event types if needed
                        error(CODE_INVALID_OPTION, "tyui_staff_draw: unsupported staff event type %d", staff_event->staff_event_type);
                        break;
                }
                break;
            default:
                // handle other event types if needed
                error(CODE_INVALID_OPTION, "tyui_staff_draw: unsupported event type %d", event->event_type);
                break;
        }

        // draw the event at the correct position
        pt2_t event_pos = {
            .x = bounds->pos.x + (event->event_pos.bar * theme->bar_width) + px_offset,
            .y = bounds->pos.y + (bounds->size.height / 2) - (theme->lines.thickness / 2)
        };
    }

    
    // continue searching one bar at a time until we have enough events to fill the screen
    search_start = search_end;
    search_end = rhythmic_pos_from_bar_beat(staff->timeline.base->rhythm, search_start.bar + 1, 0);

    canvas_draw_vline(canvas, staff_bounds.pos.x + current_beat_offset, 
        bounds->pos.y, bounds->size.height, theme->selection_bar.color, theme->selection_bar.thickness);

    ticks_t ticks_offset = rhythm_get_bar_duration(staff->timeline.base->rhythm) * params->staff_pos.ticks;
    
    
    // if we reach here, we have drawn all the events we could find so any remaining space on the
    // staff timeline is "empty" and we should fill it with empty bars
    udim_t bar_width = MAX(theme->bar_width, MUSIC_STAFF_BAR_MIN_WIDTH);


    // draw the current measure bar, which may straddle the current selection marker
    float measure_progress = (float)current_beat / staff->timeline.base->rhythm->beat_precision;
    symbol_bounds.pos.x = (current_beat_offset + px_offset) - (bar_width * (measure_progress));
    if (symbol_bounds.pos.x >= 0) {
        // draw the previous measure bar if it is not off screen
        tyui_draw_musisync_symbol(canvas, MUSISYNC_BAR, (pt2_t){
                .x = symbol_bounds.pos.x, 
                .y = staff_bounds.pos.y + theme->lines.thickness
            }, theme->lines.color, theme->symbols.font_size, ANCHOR_TOP_CENTER, &symbol_bounds);
    }
    symbol_bounds.pos.x = (current_beat_offset + px_offset) + (bar_width * (1.0f - measure_progress));
    // draw the next measure bar if it is not off screen
    if (symbol_bounds.pos.x <= staff_bounds.pos.x + staff_bounds.size.width) {
        tyui_draw_musisync_symbol(canvas, MUSISYNC_BAR, (pt2_t){
                .x = symbol_bounds.pos.x, 
                .y = staff_bounds.pos.y + theme->lines.thickness
            }, theme->lines.color, theme->symbols.font_size, ANCHOR_TOP_CENTER, &symbol_bounds);
        px_offset = (symbol_bounds.pos.x + symbol_bounds.size.width) - current_beat_offset;
    }
    

    while (current_beat_offset + px_offset < staff_bounds.size.width) {
        tyui_draw_musisync_symbol(canvas, MUSISYNC_BAR, (pt2_t){
                .x = current_beat_offset + px_offset, 
                .y = staff_bounds.pos.y + theme->lines.thickness
            }, 
            theme->lines.color, theme->symbols.font_size, ANCHOR_TOP_CENTER, &symbol_bounds);
        last_bar_x = current_beat_offset + px_offset;
        px_offset += bar_width + symbol_bounds.size.width;
    }

    if (current_measure == 0 || params->always_draw_clef) {
        // TODO: draw clef symbol
        musisync_symbol_t clef = musisync_symbol_from_clef(staff->clef);
        pt2_t clef_pos = {
            .x = staff_bounds.pos.x + theme->clef_offset,
            .y = staff_bounds.pos.y = staff_center_y
        };

        tyui_draw_musisync_symbol(canvas, clef, clef_pos, theme->symbols.color, 
            theme->symbols.font_size, ANCHOR_MIDDLE_LEFT, &symbol_bounds);
    }

    return CODE_SUCCESS;
}



#endif
