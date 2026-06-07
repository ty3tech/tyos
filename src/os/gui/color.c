#include "t3/gui/color.h"
#include "t3/math.h"
#include "t3/rand.h"


#if OS_CAPS(GUI_COLOR)


// TODO: color calculations need to take into accound various settings of the display
// to accurately calculate and format color data:
// - color mode/bitdepth for starters (mono, 8-bit, 16-bit, etc.)
// - RGB order (RGB/BGR)
// - RGBA order (RGBA/ARGB)
// - interface format (spi3/spi4/i2c), e.g. spi3 requires a command bit and color is shifted differently


color_t MONO_THRESHOLD = GRAYSCALE(COLOR_MONO_CHANNEL_THRESHOLD);

#define COLOR_MONO_THRESHOLD MONO_THRESHOLD
#define COLOR_MONO_THRESHOLD_FLOAT .05

len_t color_pack_bytes(color_t *color, color_mode_t color_mode, dim_t total_px, 
    pt1_t px_start, pt1_t *px_offset, uint8_t *px_buf) {
    color_t color_converted = 0;
    if (color_mode == COLOR_MODE_DEFAULT) {
        return 0; // no color mode defined
    }
    if_not_try(color_convert_to(color, color_mode, &color_converted)) {
        return 0; // conversion failed
    }
    
    if (color_mode == COLOR_MODE_RGB888) {
        // color_t color24 = color_bitdepth_convert(color, BITDEPTH_24);
        px_buf[0] = (color_converted >> 16) & 0xFF;
        px_buf[1] = (color_converted >> 8) & 0xFF;
        px_buf[2] = color_converted & 0xFF;
        (*px_offset)++;
        return 3;
    } else if (color_mode == COLOR_MODE_RGB666) {
        // RGB666 splits 1 pixels into 3 bytes each with 6 MSBs of color, and 2 LSBs of padding
        // color_t color18 = color_bitdepth_convert(color, BITDEPTH_18);
        px_buf[0] = (color_converted >> 16) & 0xFC; // pad last 2 bits
        px_buf[1] = (color_converted >> 8) & 0xFC;
        px_buf[2] = (color_converted << 2) & 0xFC;
        return 3;
    } else if (color_mode == COLOR_MODE_RGB565) {
        // RGB565 splits 1 pixels evenly into 2 bytes
        // color_t color16 = color_bitdepth_convert(color, BITDEPTH_16);
        px_buf[0] = (color_converted >> 8) & 0xFF;
        px_buf[1] = color_converted & 0xFF;
        return 2;
    } else if (color_mode == COLOR_MODE_RGB444) {
        // rgb444 splits 2 pixels evenly into 3 bytes
        // 1 pixel = 12 bits, 2 pixels = 24 bits = 3 bytes
        // 1st pixel: px_buf[0]=RRRRGGGG, px_buf[1]=BBBBXXXX
        // 2nd pixel: px_buf[1]=XXXXRRRR, px_buf[2]=GGGGBBBB
        // so if we have an odd number of pixels, the last byte needs to be 0-padded
        // color_t color12 = color_bitdepth_convert(color, BITDEPTH_12);
        px_buf[0] = (color_converted >> 4) & 0xFF;
        px_buf[1] = (color_converted << 4) & 0xF0;
        (*px_offset)++;
        if (*px_offset < total_px) {
            px_buf[1] |= ((color_converted >> 8) & 0x0F);
            px_buf[2] = (color_converted & 0xFF);
            return 3;
        } else {
            return 2;
        }
    } else if (color_mode == COLOR_MODE_MONO) {
        // mono splits 1 byte into 8 on/off pixels
        // if we have an odd number of px, the last byte needs to be 0-padded
        // color_t color1 = color_bitdepth_convert(color, BITDEPTH_1);
        pt1_t remain = total_px - (*px_offset);
        uint8_t ipx = px_start;

        if (px_start > 0) {
            // if first px is offset from the beginning, only fill the remaining bits
            for (uint16_t i = px_start % 8; i < 8; i++) {
                px_buf[0] |= (color_converted > 0 ? 1 : 0) << i;
                ipx++;
                remain--;
                (*px_offset)++;
            }
        }

        // fill any solid bytes
        while (remain > 7 && ipx < 32) {
            // px_buf[ipx / 8] |= (color->color1 << (ipx % 8));
            px_buf[ipx / 8] = (color_converted > 0 ? 1 : 0) * 255; // 0 or 255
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
                px_buf[ipx / 8] |= ((color_converted > 0 ? 1 : 0) << remain);
                remain--;
                (*px_offset)++;
            }
        }

        return ((ipx - 1) / 8) + 1;
    } else {
        return 0;
    }
}

len_t color_get_bytes(color_t *color, color_mode_t color_mode, len_t *out_px_cnt, slen_t *out_bits_per_px, uint8_t *buf) {
    color_t color_converted = 0;
    if (color_mode == COLOR_MODE_DEFAULT) {
        return 0; // no color mode defined
    }
    if_not_try(color_convert_to(color, color_mode, &color_converted)) {
        return 0; // conversion failed
    }
    
    if (color_mode == COLOR_MODE_RGB888) {
        // color_t color24 = color_bitdepth_convert(color, BITDEPTH_24);
        buf[0] = (color_converted >> 16) & 0xFF;
        buf[1] = (color_converted >> 8) & 0xFF;
        buf[2] = color_converted & 0xFF;
        *out_px_cnt = 1;
        *out_bits_per_px = 24;
        return 3;
    } else if (color_mode == COLOR_MODE_RGB666) {
        // color_t color18 = color_bitdepth_convert(color, BITDEPTH_18);
        buf[0] = (color_converted >> 16) & 0x03; // only keep last 2 bits
        buf[1] = (color_converted >> 8) & 0xFF;
        buf[2] = color_converted & 0xFF;
        *out_px_cnt = 1;
        *out_bits_per_px = 24;
        return 3;
    } else if (color_mode == COLOR_MODE_RGB565) {
        // color_t color16 = color_bitdepth_convert(color, BITDEPTH_16);
        buf[0] = (color_converted >> 8) & 0xFF;
        buf[1] = color_converted & 0xFF;
        *out_px_cnt = 1;
        *out_bits_per_px = 16;
        return 2;
    } else if (color_mode == COLOR_MODE_RGB444) {
        // color_t color12 = color_bitdepth_convert(color, BITDEPTH_12);
        buf[0] = (color_converted >> 4) & 0xFF;
        buf[1] = (color_converted & 0x0F) & ((color_converted >> 8) & 0x0F);
        buf[2] = (color_converted & 0xFF);
        *out_px_cnt = 2;
        *out_bits_per_px = 12;
        return 2;
    } else if (color_mode == COLOR_MODE_MONO) {
        // color_t color1 = color_bitdepth_convert(color, BITDEPTH_1);
        buf[0] = color_converted > 0 ? 0xff : 0x00;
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
    switch (color_mode) {
        case COLOR_MODE_MONO:
            return BITDEPTH_1;
        case COLOR_MODE_RGB111:
        case COLOR_MODE_BGR111:
            return BITDEPTH_3;
        case COLOR_MODE_RGB444:
        case COLOR_MODE_BGR444:
            return BITDEPTH_12;
        case COLOR_MODE_RGB565:
        case COLOR_MODE_BGR565:
            return BITDEPTH_16;
        case COLOR_MODE_RGB666:
        case COLOR_MODE_BGR666:
            return BITDEPTH_18;
        case COLOR_MODE_RGB888:
        case COLOR_MODE_BGR888:
            return BITDEPTH_24;
        case COLOR_MODE_RGBA8888:
        case COLOR_MODE_ARGB8888:
        case COLOR_MODE_BGRA8888:
        case COLOR_MODE_ABGR8888:
            return BITDEPTH_32;
        default:
            error(CODE_INVALID_OPTION, "invalid or unimplemented color_mode: %u", color_mode);
            return 0;
    }
}

int8_t bitdepth_bytes_per_px(bitdepth_t bd) {
    if (bd == 0) {
        return 0;
    }
    if (bd < BITS_PER_BYTE) {
        // negative return value indicates bits per pixel
        return -BITS_PER_BYTE / bd;
    } else {
        divmodu32_result_t dm = divmodu32(bd, 8);
        return dm.quotient + (dm.remainder > 0 ? 1 : 0);
    }
}

int8_t color_mode_bytes_per_px(color_mode_t color_mode) {
    bitdepth_t bd = color_mode_bitdepth(color_mode);
    return bitdepth_bytes_per_px(bd);
}

datatype_t bitdepth_to_datatype(bitdepth_t bd) {
    switch (bd) {
        case BITDEPTH_32:
        case BITDEPTH_24:
        case BITDEPTH_18:
            return DATATYPE_UINT32;
        case BITDEPTH_16:
        case BITDEPTH_12:
            return DATATYPE_UINT16;
        case BITDEPTH_8:
        case BITDEPTH_3:
            return DATATYPE_UINT8;
        case BITDEPTH_1:    
            return DATATYPE_BOOL;
        default:
            return DATATYPE_UNKNOWN;
    }
}

color_t color_bitdepth_convert_from(color_t *self, bitdepth_t from_bitdepth, bitdepth_t target_bitdepth) {
    if (from_bitdepth == target_bitdepth) {
        return *self;
    } else if (target_bitdepth > CFG_GUI_COLOR_MAX_BITDEPTH) {
        target_bitdepth = CFG_GUI_COLOR_MAX_BITDEPTH;
    }

    float diff = (float)target_bitdepth / from_bitdepth;
    float result = ((float)*self * diff);

    uint32_t max_value = MAX_BIT_VALUE(target_bitdepth);
    // uint32_t max_value = (uint32_t)((uint64_t)((1 << (uint64_t)CFG_GUI_COLOR_MAX_BITDEPTH) - 1));
    if (result > max_value) {
        return (color_t)max_value;
    }

    if (target_bitdepth == BITDEPTH_1) {
        if (result < 1.0 && result >= COLOR_MONO_THRESHOLD_FLOAT) {
            // round up above a certain fractional threshold
            result = 1;
        }
        return result >= COLOR_MONO_THRESHOLD;
    }

    return (color_t)result;

    // if (target_bitdepth < from_bitdepth) {
    //     float diff = (float)target_bitdepth / CFG_GUI_COLOR_MAX_BITDEPTH;
    //     color_t result = (color_t)((float)*self * diff);
    //     return result;
    // } else if (target_bitdepth > from_bitdepth) {
    //     float diff = (float)target_bitdepth / CFG_GUI_COLOR_MAX_BITDEPTH;
    // } else {
    //     return *self;
    // }
}

color_t color_bitdepth_convert(color_t *self, bitdepth_t target_bitdepth) {
    return color_bitdepth_convert_from(self, CFG_GUI_COLOR_MAX_BITDEPTH, target_bitdepth);
}

code_t color_convert(color_t *src_color, color_mode_t src_color_mode,
    color_mode_t target_color_mode, color_t *out_color) {
    if (src_color_mode == target_color_mode) {
        *out_color = *src_color;
        return CODE_SUCCESS;
        // return *src_color;
    }

    color_channels_t channels;
    try_fail_seq(
        color_get_channels(src_color, src_color_mode, &channels),
        color_channels_convert(&channels, target_color_mode, out_color));
    
    return CODE_SUCCESS;
}

code_t color_convert_to(color_t *src_color, color_mode_t target_color_mode, color_t *out_color) {
    return color_convert(src_color, __COLOR_MODE_NATIVE, target_color_mode, out_color);
}

code_t color_convert_from(color_t *src_color, color_mode_t src_color_mode, color_t *out_color) {
    return color_convert(src_color, src_color_mode, __COLOR_MODE_NATIVE, out_color);
}

bool color_equals(color_t c1, color_t c2) {
    return c1 == c2;
}

bool color_is_visible(color_t c1) {
    if (CFG_GUI_COLOR_MAX_BITDEPTH > 24) {
        
    } else {
        return true;
    }
}

void color_set_mono_threshold(color_t threshold) {
    MONO_THRESHOLD = threshold;
}

#if OS_CAPS(CORE_NULLABLE)
void nullable_color_set(nullable_color_t *nullable, color_t value) {
    nullable_set(nullable, bitdepth_to_datatype(CFG_GUI_COLOR_MAX_BITDEPTH), value);
}
#endif

static color_ch_t __scale_color_ch(color_ch_t ch, color_ch_t max) {
    return (color_ch_t)(((float)ch / max) * COLOR_CH_MAX);
}

static color_ch_t __parse_color_ch(color_t color, slen_t start, slen_t len) {
    return __scale_color_ch((color >> start) & len, len);
}

// TODO: can we scale channels without using floats? need to simply find the bit difference between the 
// channel and the max channel value, then either divide or multipy by that difference
// divide if we are scaling down, multiply if we are scaling up
#define __scale_color_ch(_ch, _max) (color_ch_t)(((float)_ch / _max) * COLOR_CH_MAX);

#define __parse_color_ch(_color, _start, _len) __scale_color_ch((((_color) >> _start) & _len), _len)

uint32_t color_channels_magnitude(color_channels_t *channels) {
    // Calculate the magnitude of the color channels
    return (uint32_t)sqrtf(
        (float)(channels->r * channels->r) +
        (float)(channels->g * channels->g) +
        (float)(channels->b * channels->b));
}

code_t color_get_channels(color_t *self, color_mode_t color_mode, color_channels_t *out_channels) {
    // TODO: implement remaining color modes
    if (color_mode == COLOR_MODE_RGBA8888) {
        out_channels->r = (*self >> 24) & __COLOR_CHANNEL_MAX_8;
        out_channels->g = (*self >> 16) & __COLOR_CHANNEL_MAX_8;
        out_channels->b = (*self >> 8) & __COLOR_CHANNEL_MAX_8;
        out_channels->a = *self & __COLOR_CHANNEL_MAX_8;
    } else if (color_mode == COLOR_MODE_ARGB8888) {
        out_channels->a = (*self >> 24) & __COLOR_CHANNEL_MAX_8;
        out_channels->r = (*self >> 16) & __COLOR_CHANNEL_MAX_8;
        out_channels->g = (*self >> 8) & __COLOR_CHANNEL_MAX_8;
        out_channels->b = *self & __COLOR_CHANNEL_MAX_8;
    } else if (color_mode == COLOR_MODE_BGRA8888) {
        out_channels->b = (*self >> 24) & __COLOR_CHANNEL_MAX_8;
        out_channels->g = (*self >> 16) & __COLOR_CHANNEL_MAX_8;
        out_channels->r = (*self >> 8) & __COLOR_CHANNEL_MAX_8;
        out_channels->a = *self & __COLOR_CHANNEL_MAX_8;
    } else if (color_mode == COLOR_MODE_ABGR8888) {
        out_channels->a = (*self >> 24) & __COLOR_CHANNEL_MAX_8;
        out_channels->b = (*self >> 16) & __COLOR_CHANNEL_MAX_8;
        out_channels->g = (*self >> 8) & __COLOR_CHANNEL_MAX_8;
        out_channels->r = *self & __COLOR_CHANNEL_MAX_8;
    } else if (color_mode == COLOR_MODE_RGB888) {
        out_channels->r = (*self >> 16) & __COLOR_CHANNEL_MAX_8;
        out_channels->g = (*self >> 8) & __COLOR_CHANNEL_MAX_8;
        out_channels->b = *self & __COLOR_CHANNEL_MAX_8;
        out_channels->a = 255;
    } else if (color_mode == COLOR_MODE_BGR888) {
        out_channels->b = (*self >> 16) & __COLOR_CHANNEL_MAX_8;
        out_channels->g = (*self >> 8) & __COLOR_CHANNEL_MAX_8;
        out_channels->r = *self & __COLOR_CHANNEL_MAX_8;
        out_channels->a = 255; // no alpha in BGR888
    } else if (color_mode == COLOR_MODE_RGB666) {
        // RGB666 splits 1 pixels into 3 bytes each with 6 MSBs of color, and 2 LSBs of padding
        // BGR666 is the same,
        out_channels->r = __parse_color_ch(*self, 16, __COLOR_CHANNEL_MAX_6);
        out_channels->g = __parse_color_ch(*self, 8, __COLOR_CHANNEL_MAX_6);
        out_channels->b = __parse_color_ch(*self, 0, __COLOR_CHANNEL_MAX_6);
        out_channels->a = 255;
    } else if (color_mode == COLOR_MODE_BGR666) {
        // RGB666 splits 1 pixels into 3 bytes each with 6 MSBs of color, and 2 LSBs of padding
        // BGR666 is the same,
        out_channels->b = __parse_color_ch(*self, 16, __COLOR_CHANNEL_MAX_6);
        out_channels->g = __parse_color_ch(*self, 8, __COLOR_CHANNEL_MAX_6);
        out_channels->g = __parse_color_ch(*self, 0, __COLOR_CHANNEL_MAX_6);
        out_channels->a = 255;
    } else if (color_mode == COLOR_MODE_RGB565) {
        out_channels->r = __parse_color_ch(*self, 11, __COLOR_CHANNEL_MAX_5);
        out_channels->g = __parse_color_ch(*self, 5, __COLOR_CHANNEL_MAX_6);
        out_channels->b = __parse_color_ch(*self, 0, __COLOR_CHANNEL_MAX_5);
        out_channels->a = 255;
    } else if (color_mode == COLOR_MODE_RGB444) {
        out_channels->r = (*self >> 8) & __COLOR_CHANNEL_MAX_4;
        out_channels->g = (*self >> 4) & __COLOR_CHANNEL_MAX_4;
        out_channels->b = *self & __COLOR_CHANNEL_MAX_4;
        out_channels->a = 255;
    } else if (color_mode == COLOR_MODE_RGB111) {
        // RGB111 splits 1 pixel into 3 bytes each with 3 MSBs of color, and 5 LSBs of padding
        out_channels->r = __parse_color_ch(*self, 2, __COLOR_CHANNEL_MAX_1);
        out_channels->g = __parse_color_ch(*self, 1, __COLOR_CHANNEL_MAX_1);
        out_channels->b = __parse_color_ch(*self, 0, __COLOR_CHANNEL_MAX_1);
        out_channels->a = 255;
    } else if (color_mode == COLOR_MODE_BGR111) {
        // BGR111 splits 1 pixel into 3 bytes each with 3 MSBs of color, and 5 LSBs of padding
        out_channels->b = __parse_color_ch(*self, 2, __COLOR_CHANNEL_MAX_1);
        out_channels->g = __parse_color_ch(*self, 1, __COLOR_CHANNEL_MAX_1);
        out_channels->r = __parse_color_ch(*self, 0, __COLOR_CHANNEL_MAX_1);
        out_channels->a = 255;
    } else if (color_mode == COLOR_MODE_MONO) {
        // mono is a single bit, so we just return the red channel
        out_channels->r = (*self >= __COLOR_MONO_THRESHOLD_1) ? COLOR_CH_MAX : 0;
        out_channels->g = out_channels->b = out_channels->a = 0;
    } else {
        return error(CODE_INVALID_OPTION, "invalid or unimplemented color_mode: %u", color_mode);
    }
    return CODE_SUCCESS;
}

code_t color_channels_convert(color_channels_t *channels, color_mode_t color_mode, color_t *out_color) {
    // TODO: implement remaining color modes
    // *out_color = RGBA(channels->r, channels->g, channels->b, channels->a);
    // return CODE_SUCCESS;
    
    if (color_mode == COLOR_MODE_RGBA8888) {
        *out_color = (channels->r << 24) | (channels->g << 16) | (channels->b << 8) | (channels->a);
    } else if (color_mode == COLOR_MODE_ARGB8888) {
        *out_color = (channels->a << 24) | (channels->r << 16) | (channels->g << 8) | channels->b;
    } else if (color_mode == COLOR_MODE_BGRA8888) {
        *out_color = (channels->b << 24) | (channels->g << 16) | (channels->r << 8) | channels->a;
    } else if (color_mode == COLOR_MODE_ABGR8888) {
        *out_color = (channels->a << 24) | (channels->b << 16) | (channels->g << 8) | channels->r;
    } else if (color_mode == COLOR_MODE_BGR888) {
        *out_color = (channels->b << 16) | (channels->g << 8) | channels->r;
    } else if (color_mode == COLOR_MODE_RGB666) {
        *out_color = ((channels->r & 0xFC) << 16) | ((channels->g & 0xFC) << 8) | (channels->b & 0xFC);
    } else if (color_mode == COLOR_MODE_BGR666) {
        *out_color = ((channels->b & 0xFC) << 16) | ((channels->g & 0xFC) << 8) | (channels->r & 0xFC);
    } else if (color_mode == COLOR_MODE_RGB565) {
        *out_color = (color_t)__RGB565(channels->r, channels->g, channels->b);
        // *out_color = __scale_color_ch(channels->r, __COLOR_CHANNEL_MAX_8) | ((channels->r & 0xF8) << 8) | ((channels->g & 0xFC) << 3) | (channels->b >> 3);
    } else if (color_mode == COLOR_MODE_BGR565) {
        *out_color = ((channels->b & 0xF8) << 8) | ((channels->g & 0xFC) << 3) | (channels->r >> 3);
    } else if (color_mode == COLOR_MODE_RGB444) {
        *out_color = ((channels->r & 0xF0) << 8) | ((channels->g & 0xF0) << 4) | (channels->b & 0xF0);
    } else if (color_mode == COLOR_MODE_BGR444) {
        *out_color = ((channels->b & 0xF0) << 8) | ((channels->g & 0xF0) << 4) | (channels->r & 0xF0);
    } else if (color_mode == COLOR_MODE_RGB111) {
        *out_color = ((channels->r & 0xE0) << 16) | ((channels->g & 0xE0) << 8) | (channels->b & 0xE0);
    } else if (color_mode == COLOR_MODE_BGR111) {
        *out_color = ((channels->b & 0xE0) << 16) | ((channels->g & 0xE0) << 8) | (channels->r & 0xE0);
    } else if (color_mode == COLOR_MODE_MONO) {
        // mono is a single bit, so we just return the red channel
        *out_color = color_channels_magnitude(channels) > __COLOR_MONO_THRESHOLD_1 ? COLOR_CH_MAX : 0;
    } else {
        return error(CODE_INVALID_OPTION, "invalid or unimplemented color_mode: %u", color_mode);
    }

    return CODE_SUCCESS;
}

static color_ch_t __color_channel_premultiply(color_ch_t ch, float alphaf, alpha_mode_t alpha_mode) {
    if (alpha_mode == ALPHA_MODE_NONE || alpha_mode == ALPHA_MODE_STRAIGHT) {
        return ch * alphaf;
    } else if (alpha_mode == ALPHA_MODE_PREMULTIPLIED) {
        return ch;
    } else {
        error(CODE_INVALID_OPTION, "invalid or unimplemented alpha_mode: %u", alpha_mode);
        return ch;
    }
}

// https://en.wikipedia.org/wiki/Alpha_compositing
static color_ch_t __color_channel_composite(color_ch_t color_a, color_ch_t color_b, color_ch_t alpha,  
    alpha_mode_t alpha_mode_a, alpha_mode_t alpha_mode_b, alpha_compositing_t compositing_op) {
    
    if (compositing_op == ALPHA_COMPOSITING_NONE) {
        return color_b;
    } else if (compositing_op == ALPHA_COMPOSITING_OVER) {
        float alphaf = (float)alpha / COLOR_CH_MAX;

        if (alpha_mode_b == ALPHA_MODE_STRAIGHT) {
            float alpha_out = alphaf + (1.0f - alphaf);
            color_t color_out = (color_a * alphaf) + (color_b * (1.0f - alphaf));
            color_out /= alpha_out;
            if (color_out > COLOR_CH_MAX) {
                color_out = COLOR_CH_MAX;
            }
            return (color_ch_t)color_out;
        } else if (alpha_mode_b == ALPHA_MODE_PREMULTIPLIED) {
            color_t color_out = color_a + (color_b * (1.0f - alphaf));
            if (color_out > COLOR_CH_MAX) {
                color_out = COLOR_CH_MAX;
            }
            return (color_ch_t)color_out;
        } else {
            error(CODE_INVALID_OPTION, "invalid or unimplemented alpha_mode: %u", alpha_mode_b);
            return color_a;
        }
        
        // color_a = __color_channel_premultiply(color_a, alphaf, alpha_mode_a);
        color_b = __color_channel_premultiply(color_b, alphaf, alpha_mode_b);

        color_a = (1.0f - alphaf) * color_a;
        // color_b = color_b * alphaf;
        uint16_t total = color_a + color_b;
        if (total > COLOR_CH_MAX) {
            total = COLOR_CH_MAX;
        }
        return (color_ch_t)total;
    } else {
        error(CODE_INVALID_OPTION, "invalid or unimplemented compositing_op: %u", compositing_op);
        return color_a;
    }
    
    // return (color_ch_t)((uint16_t)(((1.0f - alphaf) * base) + (add * alphaf)));
}

// code_t color_channels_composite(color_channels_t *a, color_channels_t *b, color_channels_t *out_color) {
//     out_color->r = (color_ch_t)((uint16_t)a->r + (b->r * (COLOR_CH_MAX - a->a)));
//     out_color->g = (color_ch_t)((uint16_t)a->g + (b->g * (COLOR_CH_MAX - a->a)));
//     out_color->b = (color_ch_t)((uint16_t)a->b + (b->b * (COLOR_CH_MAX - a->a)));
//     out_color->a = (color_ch_t)((uint16_t)a->a + (b->a * (COLOR_CH_MAX - a->a)));
//     return CODE_SUCCESS;
// }

// https://en.wikipedia.org/wiki/Alpha_compositing
code_t color_channels_composite(color_channels_t *color_a, color_channels_t *color_b, 
    alpha_mode_t alpha_mode_a, alpha_mode_t alpha_mode_b, alpha_compositing_t compositing_op, 
    color_channels_t *out_color) {
    if (compositing_op == ALPHA_COMPOSITING_NONE) {
        *out_color = *color_b;
    } else if (compositing_op == ALPHA_COMPOSITING_OVER) {
        if (color_a->a < COLOR_CH_MAX) {
            return error(CODE_INVALID_OPTION, "base color must be opaque");
        }
        out_color->r = __color_channel_composite(color_a->r, color_b->r, color_b->a, alpha_mode_a, alpha_mode_b, compositing_op);
        out_color->g = __color_channel_composite(color_a->g, color_b->g, color_b->a, alpha_mode_a, alpha_mode_b, compositing_op);
        out_color->b = __color_channel_composite(color_a->b, color_b->b, color_b->a, alpha_mode_a, alpha_mode_b, compositing_op);
        // TODO: alpha compositing? not sure if this is needed, maybe for 32-bit color modes?
        out_color->a = COLOR_CH_MAX;
    } else {
        return error(CODE_INVALID_OPTION, "invalid or unimplemented compositing_op: %u", compositing_op);
    }
    return CODE_SUCCESS;
}

#if OS_CAPS(CORE_RAND)
color_channels_t color_channels_random(bool rand_alpha) {
    color_channels_t color;
    color.r = randu8();
    color.g = randu8();
    color.b = randu8();
    color.a = rand_alpha ? randu8() : 255;
    return color;
}

color_t color_random(color_mode_t color_mode) {
    color_channels_t color = color_channels_random(false);
    color_t result;
    if (color_channels_convert(&color, color_mode, &result) < CODE_SUCCESS) {
        return COLOR_EMPTY;
    }
    return result;
}
#endif

float color_get_luminance(color_t color, color_mode_t color_mode) {
    // https://en.wikipedia.org/wiki/Luma_(video)
    // https://en.wikipedia.org/wiki/Relative_luminance
    // https://www.w3.org/TR/WCAG20/#relativeluminancedef
    color_channels_t channels;
    if (color_get_channels(&color, color_mode, &channels) < CODE_SUCCESS) {
        return 0.0f;
    }

    float r = (float)channels.r / COLOR_CH_MAX;
    float g = (float)channels.g / COLOR_CH_MAX;
    float b = (float)channels.b / COLOR_CH_MAX;

    // Rec. 709 coefficients
    return (0.2126f * r + 0.7152f * g + 0.0722f * b);
}

float color_get_contrast_ratio(color_t color1, color_mode_t color_mode1, 
    color_t color2, color_mode_t color_mode2) {
    // https://www.w3.org/TR/WCAG20/#contrast-ratiodef
    float lum1 = color_get_luminance(color1, color_mode1);
    float lum2 = color_get_luminance(color2, color_mode2);

    if (lum1 > lum2) {
        return (lum1 + 0.05f) / (lum2 + 0.05f);
    } else {
        return (lum2 + 0.05f) / (lum1 + 0.05f);
    }
}

bool color_is_contrasting(color_t color1, color_mode_t color_mode1, 
    color_t color2, color_mode_t color_mode2, float threshold) {
    // https://www.w3.org/TR/WCAG20/#contrast-ratiodef
    float ratio = color_get_contrast_ratio(color1, color_mode1, color2, color_mode2);
    return ratio >= threshold;
}

bool color_is_dark(color_t color, color_mode_t color_mode) {
    // https://www.w3.org/TR/WCAG20/#contrast-ratiodef
    float lum = color_get_luminance(color, color_mode);
    return lum < 0.5f; // threshold for dark colors
}

bool color_is_light(color_t color, color_mode_t color_mode) {
    // https://www.w3.org/TR/WCAG20/#contrast-ratiodef
    float lum = color_get_luminance(color, color_mode);
    return lum >= 0.5f; // threshold for light colors
}




//******** COLOR_PALETTE *********//
color_palette_t *color_palette_create(color_palette_config_t *config) {
    color_palette_t *palette = mem->alloc(sizeof(color_palette_t));
    if (palette == NULL) {
        error(CODE_ALLOC_FAIL, "failed to allocate color_palette_t");
        return NULL;
    }

    color_palette_init(palette, config);
    return palette;
}

code_t color_palette_init(color_palette_t *palette, color_palette_config_t *config) {
    if (config == NULL) {
        config = &COLOR_PALETTE_CONFIG();
    }

    palette->color_mode = config->color_mode;
    bitdepth_t bd = color_mode_bitdepth(config->color_mode);
    palette->color_datatype = bitdepth_to_datatype(bd);

    hashtable_config_t ht_config = HASHTABLE_CONFIG();
    ht_config.key_type = config->index_datatype;
    ht_config.init_capacity = config->init_count;
    debug_name_set(&ht_config, "color_palette_colors");

    try_fail(hashtable_init(&palette->colors, &ht_config));

    if (config->init_colors != NULL && config->init_count > 0) {
        void **ids;

        if (config->init_color_ids != NULL) {
            ids = config->init_color_ids;
        } else {
            if (config->index_datatype != HASHTABLE_KEY_INT) {
                warn("color_palette_init: init_colors provided without init_color_ids, using int index type instead of %d", config->index_datatype);
            }
            config->index_datatype = HASHTABLE_KEY_INT;
            // create a temporary array for ids that will be index based, this way we can use the same code for both int and pointer indices
            // this is only used for the initial colors, so we can use a static array
            id32_t tmp_ids[config->init_count];
            // fill the temporary array with indices
            for (len_t i = 0; i < config->init_count; i++) {
                tmp_ids[i] = i;
            }
            ids = (void **)&tmp_ids;
        }

        for (len_t i = 0; i < config->init_count; i++) {
            color_t color = config->init_colors[i];
            if (color != COLOR_EMPTY) {
                try_fail(color_palette_add(palette, color, ids[i]));
            }
        }
    }
}

code_t color_palette_add(color_palette_t *palette, color_t color, void *index) {
    return hashtable_insert(&palette->colors, &color, index);
}

color_t color_palette_get(color_palette_t *palette, void *index) {
    if (palette == NULL || index == NULL) {
        error(CODE_INVALID_ARGS, "invalid arguments to color_palette_get");
        return COLOR_EMPTY;
    }
    
    color_t *out_color = hashtable_get(&palette->colors, index);
    if (out_color == NULL) {
        error(CODE_NOT_FOUND, "color not found in palette");
        return COLOR_EMPTY;
    }
    
    return *out_color;
}

code_t color_palette_try_get(color_palette_t *palette, void *index, color_t *out_color) {
    if (palette == NULL || index == NULL || out_color == NULL) {
        return error(CODE_INVALID_ARGS, "invalid arguments to color_palette_try_get");
    }
    
    if (hashtable_try_get(&palette->colors, index, (void **)&out_color) < CODE_SUCCESS) {
        return error(CODE_NOT_FOUND, "color not found in palette");
    }
    
    return CODE_SUCCESS;
}

code_t color_palette_remove(color_palette_t *palette, void *index) {
    return hashtable_remove(&palette->colors, index, NULL);
}

code_t color_palette_remove_color(color_palette_t *palette, color_t color) {
    iterator_t it;
    hashtable_get_iterator(&palette->colors, &it, ITERATOR_TARGET_CONTAINER_ITEM, ITERATOR_ITEM_TYPE_ACTIVE, ITERATOR_DIR_FORWARD);
    while (iterator_next(&it)) {
        hashtable_entry_t *entry = it.current;
        if (color_equals(*(color_t *)entry->value, color)) {
            // found the color, remove it
            return hashtable_remove(&palette->colors, entry->key, NULL);
        }
    }
    return error(CODE_NOT_FOUND, "color not found in palette");
}

// len_t color_palette_add_range(color_palette_t *self, len_t count, ...) {
//     va_list args;
//     va_start(args, count);
//     uint32_t color;
//     for (len_t i = 0; i < count; i++) {
//         color = va_arg(args, datatype_get_size(self->color_datatype, 0, NULL));
//         arraylist_add(&self->colors, &color);
//         count++;
//     }
//     while ((color = va_arg(args, color_t))) {
//         arraylist_add(&self->colors, &color);
//         count++;
//     }
//     va_end(args);
//     return count;
// }

#endif