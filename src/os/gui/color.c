#include "t3/gui/color.h"
#include "t3/math.h"


color_t color16(uint16_t color) {
    return (color_t) {
        .color16 = color
    };
}

color_t rgb16(uint8_t r, uint8_t g, uint8_t b) {
    return color16(color565(r, g, b));
}

len_t color_get_bytes(color_t *color, color_mode_t color_mode, len_t *out_px_cnt, len_t *out_bits_per_px, uint8_t *buf) {
    if (color_mode == COLOR_MODE_RGB888) {
        buf[0] = (color->color24 >> 16) & 0xFF;
        buf[1] = (color->color24 >> 8) & 0xFF;
        buf[2] = color->color24 & 0xFF;
        *out_px_cnt = 1;
        *out_bits_per_px = 24;
        return 3;
    } else if (color_mode == COLOR_MODE_RGB666) {
        buf[0] = (color->color18 >> 16) & 0x03; // only keep last 2 bits
        buf[1] = (color->color18 >> 8) & 0xFF;
        buf[2] = color->color18 & 0xFF;
        *out_px_cnt = 1;
        *out_bits_per_px = 24;
        return 3;
    } else if (color_mode == COLOR_MODE_RGB565) {
        buf[0] = (color->color16 >> 8) & 0xFF;
        buf[1] = color->color16 & 0xFF;
        *out_px_cnt = 1;
        *out_bits_per_px = 16;
        return 2;
    } else if (color_mode == COLOR_MODE_RGB444) {
        buf[0] = (color->color12 >> 4) & 0xFF;
        buf[1] = (color->color12 & 0x0F) & ((color->color12 >> 8) & 0x0F);
        buf[2] = (color->color12 & 0xFF);
        *out_px_cnt = 2;
        *out_bits_per_px = 12;
        return 2;
    } else {
        *out_px_cnt = 0;
        *out_bits_per_px =  0;
        return 0;
    }
}


bitdepth_t color_mode_get_bitdepth(color_mode_t color_mode) {
    switch (color_mode)
    {
        case COLOR_MODE_RGB444:
            return BITDEPTH_12;
        case COLOR_MODE_RGB565:
            return BITDEPTH_16;
        case COLOR_MODE_RGB666:
            return BITDEPTH_18;
        case COLOR_MODE_RGB888:
            return BITDEPTH_24;
        case COLOR_MODE_RGBA8888:
        case COLOR_MODE_ARGB8888:
            return BITDEPTH_32;
        default:
            error(CODE_INVALID_OPTION, "invalid or unimplemented color_mode: %u", color_mode);
            return 0;
    }
}


bool color_equals(color_t c1, color_t c2) {
    return c1.color32 == c2.color32;
}


bitdepth_t color_mode_bit_depth(color_mode_t color_mode) {
    switch (color_mode) {
        case COLOR_MODE_RGB444:
            return BITDEPTH_12;
        case COLOR_MODE_RGB565:
            return BITDEPTH_16;
        case COLOR_MODE_RGB666:
            return BITDEPTH_18;
        case COLOR_MODE_RGB888:
            return BITDEPTH_24;
        case COLOR_MODE_RGBA8888:
        case COLOR_MODE_ARGB8888:
            return BITDEPTH_32;
        default:
            error(CODE_INVALID_OPTION, "invalid or unimplemented color_mode: %u", color_mode);
            return 0;
    }
}

