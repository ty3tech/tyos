#include "t3/gui/fonts.h"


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

void font_set_default(font_t *font) {
    font_t *old = default_font;
    default_font = font;

#if OS_CAPS(CORE_EVENTS)
    event_emit(&on_default_font_changed, default_font, old);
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


// const font_caps_t font_caps_true = __font_caps_true;
// const font_caps_t font_caps_false = __font_caps_false;

#if OS_CAPS(CORE_EVENTS)
__initializer__(fonts, 
    event_init(&on_default_font_changed);
    if (default_font != NULL) {
        event_emit(&on_default_font_changed, default_font, NULL);
    }
)
#endif


#endif