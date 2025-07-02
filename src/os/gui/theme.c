#include "t3/gui/theme.h"



#if OS_CAPS(GUI_THEME)

font_t *gui_text_theme_find_font(gui_text_theme_t *text_theme) {
    if (text_theme == NULL) {
        return NULL;
    }
    
    font_family_t *font_family = font_family_find(text_theme->font_family);
    if (font_family == NULL) {
        return NULL;
    }

    return font_family_find_size(font_family, text_theme->font_size);
}

#endif