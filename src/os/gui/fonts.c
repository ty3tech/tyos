#include "t3/gui/fonts.h"
#include "t3/gui/fonts/font_list.h"


#if OS_CAPS(GUI_FONTS)


font_t *default_font = NULL;
#ifdef FONT_COUNT
font_t *fonts[FONT_COUNT + 1];
#else
font_t **fonts = NULL;
#endif

#if OS_CAPS(CORE_EVENTS)
event_t on_default_font_changed;
#endif


font_family_t *font_family_find(font_family_id_t id) {
    if (id >= FONT_FAMILY_COUNT) {
        return NULL;
    }
    return font_family_list[id];
}

// returns the font with the exact given size, or NULL if not found
font_t *font_family_get_size(font_family_t *font_family, font_size_t size) {
    for (int i = 0; i < font_family->font_count; i++) {
        if (font_family->sizes[i] == size) {
            return font_family->fonts[i];
        }
    }
    return NULL;
}

// returns the font with closest size to the given size
// if the size is not found, and the font family can scale, it will scale the font
font_t *font_family_find_size(font_family_t *font_family, font_size_t size) {
    const font_t *closest = font_family_get_size(font_family, size);
    if (closest != NULL) {
        return closest;
    }

    // if we get here, the size is not found
    // check if the font family can scale
    if (font_family->can_scale != NULL && font_family->can_scale(font_family)) {
        // TODO: implement scaling
    }

    // if we get here, the size is not found and the font family cannot scale
    // return the closes size we can find
    font_size_t closest_diff = 0;
    for (int i = 0; i < font_family->font_count; i++) {
        font_size_t diff = abs(font_family->sizes[i] - size);

        if (closest == NULL || closest_diff == 0 || diff < closest_diff) {
            closest = font_family->fonts[i];
            closest_diff = diff;
        }
    }

    if (closest == NULL) {
        closest = font_family->fonts[0];
    }

    return closest;
}




void font_set_default(font_t *font) {
    font_t *old = default_font;
    default_font = font;

#if OS_CAPS(CORE_EVENTS)
    event_emit(&on_default_font_changed, (void *)default_font, (void *)old);
#endif
}

font_t *font_get_default() {
    if (default_font == NULL) {
        if (fonts != NULL) {
            return fonts[0];
        } else {
            error(CODE_NULL_REF, "no default font set and no fonts available");
            return NULL;
        }
    }
    return default_font;
}

bool font_caps_true(font_t *font) {
    return true;
}

bool font_caps_false(font_t *font) {
    return false;
}

code_t font_register(font_t *font) {
    if (fonts == NULL) {
        fonts = mem->alloc(sizeof(font_t *) * 2);
        fonts[0] = font;
        fonts[1] = NULL;
    } else {
        int i = 0;
        while (fonts != NULL && fonts[i] != NULL) {
            if (fonts[i] == font) {
                return error(CODE_DUPLICATE, "font_register: font already registered");
            }
            i++;
        }
        fonts[i] = font;
        fonts = mem->realloc(fonts, sizeof(font_t *) * (i + 2));
        fonts[i + 1] = NULL;
    }
    return CODE_SUCCESS;
}

void font_register_handler(void *args) {
    font_register((font_t *)args);
}

font_size_t font_get_fixed_size(font_t *font) {
    if (font->font_family->fixed_size) {
        for (int i = 0; i < font->font_family->font_count; i++) {
            if (font->font_family->fonts[i] == font) {
                return font->font_family->sizes[i];
            }
        }
        
        error(CODE_INVALID_ARGS, "font_get_fixed_size: font %s not found in font family", font->debug_name);
    } else {
        error(CODE_INVALID_ARGS, "font_get_fixed_size: font family is not fixed size");
    }

    return FONT_SIZE_INVALID;
}
// const font_caps_t font_caps_true = __font_caps_true;
// const font_caps_t font_caps_false = __font_caps_false;

#if OS_CAPS(CORE_EVENTS)
static void __init_fonts(void *args) {
    event_init(&on_default_font_changed);
    if (default_font != NULL) {
        event_emit(&on_default_font_changed, (void *)default_font, NULL);
    }
}

STARTUP_TASK(__init_fonts, SET_PRIORITY(PRIORITY_MIN, 10), NULL);
#endif


#endif