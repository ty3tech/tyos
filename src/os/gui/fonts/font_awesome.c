
#include "t3/text.h"
#include "t3/gui/mcu_font.h"
#include "t3/gui/fonts/font_list.h"

#if OS_CAPS(GUI_MCU_FONTS)
#if RESX_FONT_FAMILY_FONT_AWESOME

font_family_t font_awesome_fonts = {
    debug_name_init("font_awesome")
    .id = FONT_FAMILY_FONT_AWESOME,
    .font_type = FONT_TYPE_MCUFONT,
    .encoding = TEXT_ENCODING_UTF8,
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
        &font_awesome_8_font,
        &font_awesome_12_font,
        &font_awesome_16_font,
        &font_awesome_20_font,
        &font_awesome_24_font,
        &font_awesome_32_font,
        &font_awesome_48_font,
        &font_awesome_64_font,
        &font_awesome_96_font
    },
};

#endif
#endif
