#include "t3/gui/fonts.h"


#if OS_CAPS(GUI_FONTS)


static font_t *__default_font = NULL;

#if OS_CAPS(CORE_EVENTS)
event_t on_default_font_changed;
#endif

void font_set_default(font_t *font) {
    font_t *old = __default_font;
    __default_font = font;

#if OS_CAPS(CORE_EVENTS)
    event_emit(&on_default_font_changed, __default_font, old);
#endif
}

font_t *font_get_default() {
    return __default_font;
}

bool font_caps_true(font_t *font) {
    return true;
}

bool font_caps_false(font_t *font) {
    return false;
}


// const font_caps_t font_caps_true = __font_caps_true;
// const font_caps_t font_caps_false = __font_caps_false;

#if OS_CAPS(CORE_EVENTS)
__initializer__(fonts, 
    event_init(&on_default_font_changed);
    if (__default_font != NULL) {
        event_emit(&on_default_font_changed, __default_font, NULL);
    }
)
#endif


#endif