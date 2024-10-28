#include "t3/gui/fonts.h"


#if OS_CAPS(GUI_FONTS)


bool font_caps_true(font_t *font) {
    return true;
}

bool font_caps_false(font_t *font) {
    return false;
}


// const font_caps_t font_caps_true = __font_caps_true;
// const font_caps_t font_caps_false = __font_caps_false;

#endif