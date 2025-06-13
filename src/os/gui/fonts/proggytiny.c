
#include "t3/gui/mcu_font.h"
#include "t3/gui/fonts/font_list.h"

#if OS_CAPS(GUI_MCU_FONTS)
#if RESX_FONT_FAMILY_PROGGYTINY

font_family_t proggytiny_fonts = {
    .debug_name = "proggytiny",
    .id = FONT_FAMILY_PROGGYTINY,
    .font_type = FONT_TYPE_MCUFONT,
    .font_count = 6,
    .sizes = (font_size_t[6]){ 12, 16, 20, 24, 32, 64 },
    .can_scale = mcu_font_family_can_scale,
    .draw_char = mcu_font_draw_char,
    .draw_text = mcu_font_draw_text,
    .measure_text = mcu_font_measure_text,
    .fixed_size = true,
    .get_height = mcu_font_get_height,
    .get_font_size = mcu_font_get_size, .draw_text_bounds = mcu_font_draw_text_bounds,
    .fonts = (font_t*[6]){ 
        &proggytiny_12_font,
        &proggytiny_16_font,
        &proggytiny_20_font,
        &proggytiny_24_font,
        &proggytiny_32_font,
        &proggytiny_64_font
    },
};

#endif
#endif
