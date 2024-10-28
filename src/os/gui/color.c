#include "t3/gui/color.h"
#include "t3/math.h"


#if OS_CAPS(GUI_COLOR)


// TODO: color calculations need to take into accound various settings of the display
// to accurately calculate and format color data:
// - color mode/bitdepth for starters (mono, 8-bit, 16-bit, etc.)
// - RGB order (RGB/BGR)
// - RGBA order (RGBA/ARGB)
// - interface format (spi3/spi4/i2c), e.g. spi3 requires a command bit and color is shifted differently


// Convert 24-bit color to 16-bit color

#define rgb565(r, g, b) \
((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)

#define bgr565(b, g, r) \
((b & 0xF8) << 8) | ((g & 0xFC) << 3) | (r >> 3)

#define rgb666(r, g, b) \
((r & 0xFC) << 10) | ((g & 0xFC) << 4) | (b >> 2)

#define bgr666(b, g, r) \
((b & 0xFC) << 10) | ((g & 0xFC) << 4) | (r >> 2)

#define rgb888(r, g, b) \
((r << 16) | (g << 8) | b)

#define bgr888(b, g, r) \
((b << 16) | (g << 8) | r)


color_t MONO_THRESHOLD = {
    .color32 = 1
};


color_t color1(bool color) {
    return (color_t) {
        .color1 = color
    };
}

color_t color16(uint16_t color) {
    return (color_t) {
        .color16 = color
    };
}

color_t color18(uint32_t color) {
    return (color_t) {
        .color18 = color
    };
}

color_t color32(uint32_t color) {
    return (color_t) {
        .color32 = color
    };
}

color_t rgb16(uint8_t r, uint8_t g, uint8_t b) {
    return color16(rgb565(r, g, b));
}

color_t rgb18(uint8_t r, uint8_t g, uint8_t b) {
    return color16(rgb666(r, g, b));
}

color_t rgba(color8_t r, color8_t g, color8_t b, color8_t a) {
    return color32((rgb888(r, g, b) << 8) | a);
}

color_t argb(color8_t a, color8_t r, color8_t g, color8_t b) {
    return color32(rgb888(r, g, b) | (a << 24));
}

len_t color_pack_bytes(color_t *color, color_mode_t color_mode, dim_t total_px, 
    pt1_t px_start, pt1_t *px_offset, uint8_t *px_buf) {
    
    if (color_mode == COLOR_MODE_RGB888) {
        px_buf[0] = (color->color24 >> 16) & 0xFF;
        px_buf[1] = (color->color24 >> 8) & 0xFF;
        px_buf[2] = color->color24 & 0xFF;
        (*px_offset)++;
        return 3;
    } else if (color_mode == COLOR_MODE_RGB666) {
        // rgb666 splits 1 pixels into 3 bytes each with 6 MSBs of color, and 2 LSBs of padding
        px_buf[0] = (color->color18 >> 16) & 0xFC; // pad last 2 bits
        px_buf[1] = (color->color18 >> 8) & 0xFC;
        px_buf[2] = (color->color18 << 2) & 0xFC;
        return 3;
    } else if (color_mode == COLOR_MODE_RGB565) {
        // rgb565 splits 1 pixels evenly into 2 bytes
        px_buf[0] = (color->color16 >> 8) & 0xFF;
        px_buf[1] = color->color16 & 0xFF;
        return 2;
    } else if (color_mode == COLOR_MODE_RGB444) {
        // rgb444 splits 2 pixels evenly into 3 bytes
        // 1 pixel = 12 bits, 2 pixels = 24 bits = 3 bytes
        // 1st pixel: px_buf[0]=RRRRGGGG, px_buf[1]=BBBBXXXX
        // 2nd pixel: px_buf[1]=XXXXRRRR, px_buf[2]=GGGGBBBB
        // so if we have an odd number of pixels, the last byte needs to be 0-padded
        px_buf[0] = (color->color12 >> 4) & 0xFF;
        px_buf[1] = (color->color12 << 4) & 0xF0;
        (*px_offset)++;
        if (*px_offset < total_px) {
            px_buf[1] |= ((color->color12 >> 8) & 0x0F);
            px_buf[2] = (color->color12 & 0xFF);
            return 3;
        } else {
            return 2;
        }
    } else if (color_mode == COLOR_MODE_MONO) {
        // mono splits 1 byte into 8 on/off pixels
        // if we have an odd number of px, the last byte needs to be 0-padded
        pt1_t remain = total_px - (*px_offset);
        uint8_t ipx = px_start;

        if (px_start > 0) {
            // if first px is offset from the beginning, only fill the remaining bits
            for (uint16_t i = px_start % 8; i < 8; i++) {
                px_buf[0] |= (color->color32 > 0 ? 1 : 0) << i;
                ipx++;
                remain--;
                (*px_offset)++;
            }
        }

        // fill any solid bytes
        while (remain > 7 && ipx < 32) {
            // px_buf[ipx / 8] |= (color->color1 << (ipx % 8));
            px_buf[ipx / 8] = (color->color32 > 0 ? 1 : 0) * 255; // 0 or 255
            ipx += 8;
            remain -= 8;
            (*px_offset) += 8;
        }

        if (ipx < 32) {
            // *px_offset += ipx;
            if (remain > 7) {
                remain = ipx % 8;
            }

            // if we have an odd number of px, pad the last byte
            while (remain > 0) {
                px_buf[ipx / 8] |= ((color->color32 > 0 ? 1 : 0) << remain);
                remain--;
                (*px_offset)++;
            }
        }

        return ((ipx - 1) / 8) + 1;
    } else {
        return 0;
    }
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
    } else if (color_mode == COLOR_MODE_MONO) {
        buf[0] = color->color32 > 0 ? 0xff : 0x00;
        *out_px_cnt = 1;
        *out_bits_per_px = 8;
        return 1;
    } else {
        *out_px_cnt = 0;
        *out_bits_per_px =  0;
        return 0;
    }
}


bitdepth_t color_mode_bitdepth(color_mode_t color_mode) {
    switch (color_mode)
    {
        case COLOR_MODE_MONO:
            return BITDEPTH_1;
        case COLOR_MODE_GS111:
            return BITDEPTH_3;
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

void color_set_mono_threshold(color_t threshold) {
    MONO_THRESHOLD = threshold;
}

#endif