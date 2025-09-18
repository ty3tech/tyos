#include "t3/gui/tyui/musisync.h"
#include "t3/gui/fonts/font_list.h"
#include "t3/gui/mcu_font.h"
#include "t3/audio/music.h"

// TODO: rename to just draw?

#if OS_CAPS(GUI_TYUI_MUSISYNC)
#if OS_CAPS(GUI_MCU_FONTS)
#if RESX_FONT_FAMILY_MUSISYNC


code_t tyui_draw_musisync_symbol(canvas_t *canvas, musisync_symbol_t symbol, pt2_t pos, color_t color, 
    font_size_t size, anchor_t anchor, bounds2_t *out_bounds) {
    validate(canvas != NULL);
    validate(canvas->surface != NULL);
    validate(canvas->default_font != NULL);

    if (symbol > __MUSISYNC_END) {
        return error(CODE_INVALID_VALUE, "tyui_draw_musisync_symbol: invalid symbol %d", symbol);
    }

    font_t *font = font_family_find_size(&musisync_fonts, size);
    if (font == NULL) {
        return error(CODE_NOT_FOUND, "tyui_draw_musisync_symbol: font size %d not found in family musisync", size);
    }

    // many symbols are not top-left aligned, so to find the actual pixel bounds, we need to
    // musisync_symbol_bounds which counts the whitespace around the symbol and gives us it's bounds
    // relative to the top-left corner of the symbol
    try_fail(musisync_symbol_bounds(symbol, size, out_bounds));

    if (has_all_flags(anchor, ANCHOR_MASK_VERTICAL_TOP)) {
        out_bounds->pos.y = pos.y - out_bounds->pos.y;
    } else if (has_all_flags(anchor, ANCHOR_MASK_VERTICAL_MIDDLE)) {
        out_bounds->pos.y = pos.y - out_bounds->pos.y - (out_bounds->size.height / 2);
    } else if (has_all_flags(anchor, ANCHOR_MASK_VERTICAL_BOTTOM)) {
        out_bounds->pos.y = pos.y - out_bounds->pos.y - out_bounds->size.height;
    } else {
        // default to top-left
        out_bounds->pos.y = pos.y - out_bounds->pos.y;
    }
    if (has_all_flags(anchor, ANCHOR_MASK_HORIZONTAL_LEFT)) {
        out_bounds->pos.x = pos.x - out_bounds->pos.x;
    } else if (has_all_flags(anchor, ANCHOR_MASK_HORIZONTAL_CENTER)) {
        out_bounds->pos.x = pos.x - out_bounds->pos.x - (out_bounds->size.width / 2);
    } else if (has_all_flags(anchor, ANCHOR_MASK_HORIZONTAL_RIGHT)) {
        out_bounds->pos.x = pos.x - out_bounds->pos.x - out_bounds->size.width;
    } else {
        // default to top-left
        out_bounds->pos.x = pos.x - out_bounds->pos.x;
    }
    
    // adjust the position to account for the symbol bounds
    code_t result = font->draw_char(font, canvas->surface, out_bounds->pos.x, out_bounds->pos.y, (char)symbol, color, NULL, size);
    if (result != CODE_SUCCESS) {
        return error(result, "tyui_draw_musisync_symbol: failed to draw symbol %d at position (%d, %d) with size %d",
            symbol, pos.x, pos.y, size);
    }

    return CODE_SUCCESS;
}

musisync_symbol_t musisync_symbol_from_clef(music_clef_t clef) {
    switch (clef) {
        case MUSIC_CLEF_BASS:
            return MUSISYNC_CLEF_BASS;
        case MUSIC_CLEF_TREBLE:
            return MUSISYNC_CLEF_TREBLE;
        case MUSIC_CLEF_ALTO:
            error(CODE_UNIMPLEMENTED, "musisync_symbol_from_clef: ALTO_CLEF is not yet implemented");
            return MUSISYNC_CLEF_TREBLE;
        default:
            error(CODE_INVALID_ARGS, "musisync_symbol_from_clef: unsupported clef %d", clef);
            return MUSISYNC_CLEF_TREBLE;
    }
}

musisync_symbol_t musisync_symbol_from_time_signature(rhythm_meter_t meter) {
    if (meter.top == 2) {
        if (meter.bottom == 2) {
            return MUSISYNC_TIME_2_2;
        } else if (meter.bottom == 4) {
            return MUSISYNC_TIME_2_4;
        } else if (meter.bottom == 8) {
            return MUSISYNC_TIME_2_8;
        }
    } else if (meter.top == 3) {
        if (meter.bottom == 4) {
            return MUSISYNC_TIME_3_4;
        } else if (meter.bottom == 8) {
            return MUSISYNC_TIME_3_8;
        } else if (meter.bottom == 2) {
            return MUSISYNC_TIME_3_2;
        }
    } else if (meter.top == 4) {
        if (meter.bottom == 4) {
            return MUSISYNC_TIME_4_4;
        } else if (meter.bottom == 2) {
            return MUSISYNC_TIME_4_2;
        } else if (meter.bottom == 8) {
            return MUSISYNC_TIME_6_8;
        }
    } else if (meter.top == 6 && meter.bottom == 8) {
        return MUSISYNC_TIME_6_8;
    } else if (meter.top == 9 && meter.bottom == 8) {
        return MUSISYNC_TIME_9_8;
    } else if (meter.top == 5 && meter.bottom == 4) {
        return MUSISYNC_TIME_5_4;
    } else if (meter.top == 8 && meter.bottom == 4) {
        return MUSISYNC_TIME_8_4;
    } else if (meter.top == 7 && meter.bottom == 4) {
        return MUSISYNC_TIME_7_4;
    }
    error(CODE_INVALID_ARGS, "musisync_symbol_from_time_signature: unsupported time signature %d/%d", meter.top, meter.bottom);
    return MUSISYNC_TIME_4_4; // default to 4/4 if unsupported
}

musisync_symbol_t musisync_symbol_from_rhythm(rhythm_t *rhythm) {
    return musisync_symbol_from_time_signature(rhythm->meter);
}

musisync_symbol_t musisync_symbol_from_staff_note(music_staff_note_t *staff_note, rhythm_t *rhythm) {
    uint8_t dot_count = 0;
    if (has_all_flags(staff_note->note_rhythm.flags, NOTE_RHYTHM_FLAG_DOTTED)) {
        dot_count++;
        if (has_all_flags(staff_note->note_rhythm.flags, NOTE_RHYTHM_FLAG_DOUBLE)) {
            dot_count++;
        } else if (has_all_flags(staff_note->note_rhythm.flags, NOTE_RHYTHM_FLAG_QUADRUPLE)) {
            // quadruple dotted notes don't exist, so we ignore this case
            error(CODE_UNIMPLEMENTED, "musisync_symbol_from_staff_note: quadruple dotted notes are not yet implemented");
        }
    }

    // beat_t note_len = rhythm_duration_to_beats(rhythm, staff_note->note_rhythm.duration,
    //     staff_note->note_rhythm.multiplier, staff_note->note_rhythm.tuplet, dot_count);

    // if (staff_note->note_rhythm.multiplier > 1) {
    //     note_len /= staff_note->note_rhythm.multiplier;

    //     if (note_len < 1) {
    //         // if the note cannot be divided far enough which means it spans more that one bar,
    //         // we need to adjust the note/multiplier to 
    //     }
    // } else if (staff_note->note_rhythm.multiplier < -1) {
    //     note_len /= -staff_note->note_rhythm.multiplier;
    // }

    // slen_t dot_count = 0;

    // if (staff_note->note_rhythm.flags & NOTE_RHYTHM_FLAG_DOTTED) {
    //     // single dotted notes are 1.5 times the length
    //     note_len += (note_len / 2);
    //     dot_count++;

    //     if (staff_note->note_rhythm.flags & NOTE_RHYTHM_FLAG_DOUBLE) {
    //         // double dotted notes are 1.75 times the length
    //         dot_count++;
    //         note_len += (note_len / 4); 
    //     } else if (staff_note->note_rhythm.flags & NOTE_RHYTHM_FLAG_QUADRUPLE) {
    //         // quadruple dotted notes don't exist
    //     }
    // }

    // if (has_flags(staff_note->note_rhythm.flags, NOTE_RHYTHM_FLAG_TUPLET)) {
        
    // }
    
    switch (staff_note->note_rhythm.duration) {
        case NOTE_DURATION_WHOLE:
            if (staff_note->note_rhythm.multiplier == 2) {
                if (dot_count > 0) {
                    error(CODE_UNIMPLEMENTED, "musisync_symbol_from_staff_note: dotted double whole notes are not yet implemented");
                }
                return MUSISYNC_NOTE_DOUBLE_WHOLE;
            } else if (staff_note->note_rhythm.multiplier == 4) {
                if (dot_count > 0) {
                    error(CODE_UNIMPLEMENTED, "musisync_symbol_from_staff_note: dotted quad whole notes are not yet implemented");
                }
                error(CODE_UNIMPLEMENTED, "musisync_symbol_from_staff_note: quadruple whole notes are not yet implemented");
                return MUSISYNC_NOTE_DOUBLE_WHOLE;
            } else {
                if (dot_count == 1) {
                    return MUSISYNC_NOTE_WHOLE_DOTTED;
                } else if (dot_count == 2) {
                    error(CODE_UNIMPLEMENTED, "musisync_symbol_from_staff_note: double-dotted whole notes are not yet implemented");
                    return MUSISYNC_NOTE_WHOLE_DOTTED;
                } else {
                    return MUSISYNC_NOTE_WHOLE;
                }
            }
            break;
        case NOTE_DURATION_HALF:
            if (dot_count == 1) {
                return MUSISYNC_NOTE_HALF_DOTTED;
            } else if (dot_count == 2) {
                return MUSISYNC_NOTE_HALF_DOUBLE_DOTTED;
            } else {
                return MUSISYNC_NOTE_HALF;
            }
            break;
        case NOTE_DURATION_QUARTER:
            if (dot_count == 1) {
                return MUSISYNC_NOTE_QUARTER_DOTTED;
            } else if (dot_count == 2) {
                return MUSISYNC_NOTE_QUARTER_DOUBLE_DOTTED;
            } else {
                return MUSISYNC_NOTE_QUARTER;
            }
            break;
        case NOTE_DURATION_EIGHTH:
            if (dot_count == 1) {
                return MUSISYNC_NOTE_EIGHTH_DOTTED;
            } else if (dot_count == 2) {
                error(CODE_UNIMPLEMENTED, "musisync_symbol_from_staff_note: MUSISYNC_NOTE_EIGHTH_DOUBLE_DOTTED not yet implemented");
                return MUSISYNC_NOTE_EIGHTH_DOTTED;
            } else {
                return MUSISYNC_NOTE_EIGHTH;
            }
            break;
        case NOTE_DURATION_SIXTEENTH:
            if (dot_count == 1) {
                error(CODE_UNIMPLEMENTED, "musisync_symbol_from_staff_note: MUSISYNC_NOTE_SIXTEENTH_DOTTED not yet implemented");
                return MUSISYNC_NOTE_SIXTEENTH;
            } else if (dot_count == 2) {
                error(CODE_UNIMPLEMENTED, "musisync_symbol_from_staff_note: MUSISYNC_NOTE_SIXTEENTH_DOUBLE_DOTTED not yet implemented");
                return MUSISYNC_NOTE_SIXTEENTH;
            } else {
                return MUSISYNC_NOTE_SIXTEENTH;
            }
            break;
        // case NOTE_DURATION_THIRTYSECOND: // not implemented
        default:
            error(CODE_INVALID_VALUE, "musisync_symbol_from_staff_note: unsupported note duration %d", staff_note->note_rhythm.duration);
    }
}

musisync_symbol_t musisync_symbol_from_note_sound(note_sound_t *sound) {
    validate(sound != NULL);
    validate(sound->music_note != NULL);

    music_note_t *note = sound->music_note;
    if (note == NULL) {
        return __MUSISYNC_NONE; // default to whole note if no note is provided
    }

    switch (sound->note_rhythm.duration) {
        case NOTE_DURATION_WHOLE: return MUSISYNC_NOTE_WHOLE;
        case NOTE_DURATION_HALF: return MUSISYNC_NOTE_HALF;
        case NOTE_DURATION_QUARTER: return MUSISYNC_NOTE_QUARTER;
        case NOTE_DURATION_EIGHTH: return MUSISYNC_NOTE_EIGHTH;
        case NOTE_DURATION_SIXTEENTH: return MUSISYNC_NOTE_SIXTEENTH;
        // case NOTE_DURATION_THIRTYSECOND: return MUSISYNC_NOTE_THIRTYSECOND;
        default: 
            error(CODE_INVALID_VALUE, "musisync_symbol_from_note_sound: unsupported note duration %d", sound->note_rhythm.duration);
            return MUSISYNC_NOTE_WHOLE; // fallback
    }
    
    // switch (note->midi % OCTAVE_SIZE) {
    //     case 0: return MUSISYNC_NOTE_WHOLE;
    //     case 2: return MUSISYNC_NOTE_HALF;
    //     case 4: return MUSISYNC_NOTE_QUARTER;
    //     case 6: return MUSISYNC_NOTE_EIGHTH;
    //     case 8: return MUSISYNC_NOTE_SIXTEENTH;
    //     case 10: return MUSISYNC_NOTE_THIRTYSECOND;
    //     default: return MUSISYNC_NOTE_WHOLE; // fallback
    // }
}

code_t musisync_symbol_bounds(musisync_symbol_t symbol, font_size_t size, bounds2_t *out_bounds) {
    validate(symbol <= __MUSISYNC_END);
    validate(size > 0);

    font_t *font = font_family_get_size(&musisync_fonts, size);
    if (font == NULL) {
        return error(CODE_NOT_FOUND, "musisync_symbol_size: font size %d not found in family musisync", size);
    }

    return mcu_font_get_char_bounds(font, symbol, size, out_bounds);
}

code_t musisync_symbol_rect(musisync_symbol_t symbol, font_size_t size, rect2_t *out_rect) {
    validate(symbol <= __MUSISYNC_END);
    validate(size > 0);

    font_t *font = font_family_get_size(&musisync_fonts, size);
    if (font == NULL) {
        return error(CODE_NOT_FOUND, "musisync_symbol_size: font size %d not found in family musisync", size);
    }

    return mcu_font_get_char_rect(font, symbol, size, out_rect);
}


#endif
#endif
#endif
