#include "t3/gui/tyui/musisync.h"
#include "t3/gui/fonts/font_list.h"
#include "t3/audio/music.h"

// TODO: rename to just draw?

#if OS_CAPS(GUI_MCU_FONTS)
#if RESX_FONT_FAMILY_MUSISYNC

code_t tyui_draw_musisync_symbol(canvas_t *canvas, musisync_symbol_t symbol, pt2_t pos, color_t color, font_size_t size) {
    validate(canvas != NULL);
    validate(canvas->surface != NULL);
    validate(canvas->default_font != NULL);

    if (symbol > __MUSISYNC_END) {
        return error(CODE_INVALID_VALUE, "musisync_draw: invalid symbol %d", symbol);
    }

    font_t *font = font_family_get_size(&musisync_fonts, size);
    if (font == NULL) {
        return error(CODE_NOT_FOUND, "musisync_draw: font size %d not found in family musisync", size);
    }
    code_t result = font->draw_char(font, canvas->surface, pos.x, pos.y, (char)symbol, color, NULL, size);
    if (result != CODE_SUCCESS) {
        return error(result, "musisync_draw: failed to draw symbol %d at position (%d, %d) with size %d",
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


#endif
#endif
