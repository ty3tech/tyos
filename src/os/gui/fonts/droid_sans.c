
#include "t3/text.h"
#include "t3/gui/mcu_font.h"
#include "t3/gui/fonts/font_list.h"

#if OS_CAPS(GUI_MCU_FONTS)
#if RESX_FONT_FAMILY_DROID_SANS

font_family_t droid_sans_fonts = {
    debug_name_init("droid_sans")
    .id = FONT_FAMILY_DROID_SANS,
    .font_type = FONT_TYPE_MCUFONT,
    .encoding = TEXT_ENCODING_ASCII,
    .font_count = 9,
    .sizes = (font_size_t[9]){ 8, 12, 16, 20, 24, 32, 48, 64, 96 },
    .can_scale = mcu_font_family_can_scale,
    .draw_char = mcu_font_draw_char,
    .draw_text = mcu_font_draw_text,
    .draw_text_bounds = mcu_font_draw_text_bounds,
    .measure_text = mcu_font_measure_text,
    .fixed_size = true,
    .get_height = mcu_font_get_height,
    .get_font_size = mcu_font_get_size, .draw_text_bounds = mcu_font_draw_text_bounds,
    .fonts = (font_t*[9]){ 
        &droid_sans_8_font,
        &droid_sans_12_font,
        &droid_sans_16_font,
        &droid_sans_20_font,
        &droid_sans_24_font,
        &droid_sans_32_font,
        &droid_sans_48_font,
        &droid_sans_64_font,
        &droid_sans_96_font
    },
};

#endif
#endif
