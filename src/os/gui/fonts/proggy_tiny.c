
#include "t3/text.h"
#include "t3/gui/mcu_font.h"
#include "t3/gui/fonts/font_list.h"

#if OS_CAPS(GUI_MCU_FONTS)
#if RESX_FONT_FAMILY_PROGGY_TINY

font_family_t proggy_tiny_fonts = {
    debug_name_init("proggy_tiny")
    .id = FONT_FAMILY_PROGGY_TINY,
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
        &proggy_tiny_8_font,
        &proggy_tiny_12_font,
        &proggy_tiny_16_font,
        &proggy_tiny_20_font,
        &proggy_tiny_24_font,
        &proggy_tiny_32_font,
        &proggy_tiny_48_font,
        &proggy_tiny_64_font,
        &proggy_tiny_96_font
    },
};

#endif
#endif
