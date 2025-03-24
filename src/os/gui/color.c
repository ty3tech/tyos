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


// Convert 24-bit color to 16-bit color



color_t MONO_THRESHOLD = 1;

#define COLOR_MONO_THRESHOLD MONO_THRESHOLD
#define COLOR_MONO_THRESHOLD_FLOAT .05


// color_t color1(bool color) {
//     return (color_t) {
//         .color1 = color
//     };
// }

// color_t color16(uint16_t color) {
//     return (color_t) {
//         .color16 = color
//     };
// }

// color_t color18(uint32_t color) {
//     return (color_t) {
//         .color18 = color
//     };
// }

// color_t color32(uint32_t color) {
//     return (color_t) {
//         .color32 = color
//     };
// }

// color_t rgb16(uint8_t r, uint8_t g, uint8_t b) {
//     return color16(RGB565(r, g, b));
// }

// color_t rgb18(uint8_t r, uint8_t g, uint8_t b) {
//     return color16(RGB666(r, g, b));
// }

// color_t rgba(color8_t r, color8_t g, color8_t b, color8_t a) {
//     return color32((RGB888(r, g, b) << 8) | a);
// }

// color_t argb(color8_t a, color8_t r, color8_t g, color8_t b) {
//     return color32(RGB888(r, g, b) | (a << 24));
// }

len_t color_pack_bytes(color_t *color, color_mode_t color_mode, dim_t total_px, 
    pt1_t px_start, pt1_t *px_offset, uint8_t *px_buf) {
    
    if (color_mode == COLOR_MODE_RGB888) {
        color_t color24 = color_bitdepth_convert(color, BITDEPTH_24);
        px_buf[0] = (color24 >> 16) & 0xFF;
        px_buf[1] = (color24 >> 8) & 0xFF;
        px_buf[2] = color24 & 0xFF;
        (*px_offset)++;
        return 3;
    } else if (color_mode == COLOR_MODE_RGB666) {
        // RGB666 splits 1 pixels into 3 bytes each with 6 MSBs of color, and 2 LSBs of padding
        color_t color18 = color_bitdepth_convert(color, BITDEPTH_18);
        px_buf[0] = (color18 >> 16) & 0xFC; // pad last 2 bits
        px_buf[1] = (color18 >> 8) & 0xFC;
        px_buf[2] = (color18 << 2) & 0xFC;
        return 3;
    } else if (color_mode == COLOR_MODE_RGB565) {
        // RGB565 splits 1 pixels evenly into 2 bytes
        color_t color16 = color_bitdepth_convert(color, BITDEPTH_16);
        px_buf[0] = (color16 >> 8) & 0xFF;
        px_buf[1] = color16 & 0xFF;
        return 2;
    } else if (color_mode == COLOR_MODE_RGB444) {
        // rgb444 splits 2 pixels evenly into 3 bytes
        // 1 pixel = 12 bits, 2 pixels = 24 bits = 3 bytes
        // 1st pixel: px_buf[0]=RRRRGGGG, px_buf[1]=BBBBXXXX
        // 2nd pixel: px_buf[1]=XXXXRRRR, px_buf[2]=GGGGBBBB
        // so if we have an odd number of pixels, the last byte needs to be 0-padded
        color_t color12 = color_bitdepth_convert(color, BITDEPTH_12);
        px_buf[0] = (color12 >> 4) & 0xFF;
        px_buf[1] = (color12 << 4) & 0xF0;
        (*px_offset)++;
        if (*px_offset < total_px) {
            px_buf[1] |= ((color12 >> 8) & 0x0F);
            px_buf[2] = (color12 & 0xFF);
            return 3;
        } else {
            return 2;
        }
    } else if (color_mode == COLOR_MODE_MONO) {
        // mono splits 1 byte into 8 on/off pixels
        // if we have an odd number of px, the last byte needs to be 0-padded
        color_t color1 = color_bitdepth_convert(color, BITDEPTH_1);
        pt1_t remain = total_px - (*px_offset);
        uint8_t ipx = px_start;

        if (px_start > 0) {
            // if first px is offset from the beginning, only fill the remaining bits
            for (uint16_t i = px_start % 8; i < 8; i++) {
                px_buf[0] |= (color1 > 0 ? 1 : 0) << i;
                ipx++;
                remain--;
                (*px_offset)++;
            }
        }

        // fill any solid bytes
        while (remain > 7 && ipx < 32) {
            // px_buf[ipx / 8] |= (color->color1 << (ipx % 8));
            px_buf[ipx / 8] = (color1 > 0 ? 1 : 0) * 255; // 0 or 255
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
                px_buf[ipx / 8] |= ((color1 > 0 ? 1 : 0) << remain);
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
        color_t color24 = color_bitdepth_convert(color, BITDEPTH_24);
        buf[0] = (color24 >> 16) & 0xFF;
        buf[1] = (color24 >> 8) & 0xFF;
        buf[2] = color24 & 0xFF;
        *out_px_cnt = 1;
        *out_bits_per_px = 24;
        return 3;
    } else if (color_mode == COLOR_MODE_RGB666) {
        color_t color18 = color_bitdepth_convert(color, BITDEPTH_18);
        buf[0] = (color18 >> 16) & 0x03; // only keep last 2 bits
        buf[1] = (color18 >> 8) & 0xFF;
        buf[2] = color18 & 0xFF;
        *out_px_cnt = 1;
        *out_bits_per_px = 24;
        return 3;
    } else if (color_mode == COLOR_MODE_RGB565) {
        color_t color16 = color_bitdepth_convert(color, BITDEPTH_16);
        buf[0] = (color16 >> 8) & 0xFF;
        buf[1] = color16 & 0xFF;
        *out_px_cnt = 1;
        *out_bits_per_px = 16;
        return 2;
    } else if (color_mode == COLOR_MODE_RGB444) {
        color_t color12 = color_bitdepth_convert(color, BITDEPTH_12);
        buf[0] = (color12 >> 4) & 0xFF;
        buf[1] = (color12 & 0x0F) & ((color12 >> 8) & 0x0F);
        buf[2] = (color12 & 0xFF);
        *out_px_cnt = 2;
        *out_bits_per_px = 12;
        return 2;
    } else if (color_mode == COLOR_MODE_MONO) {
        color_t color1 = color_bitdepth_convert(color, BITDEPTH_1);
        buf[0] = color1 > 0 ? 0xff : 0x00;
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
        case COLOR_MODE_GS111:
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
    } else if (target_bitdepth > CFG_MOD_COLOR_MAX_BITDEPTH) {
        target_bitdepth = CFG_MOD_COLOR_MAX_BITDEPTH;
    }

    float diff = (float)target_bitdepth / from_bitdepth;
    float result = ((float)*self * diff);

    uint32_t max_value = MAX_BIT_VALUE(target_bitdepth);
    // uint32_t max_value = (uint32_t)((uint64_t)((1 << (uint64_t)CFG_MOD_COLOR_MAX_BITDEPTH) - 1));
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
    //     float diff = (float)target_bitdepth / CFG_MOD_COLOR_MAX_BITDEPTH;
    //     color_t result = (color_t)((float)*self * diff);
    //     return result;
    // } else if (target_bitdepth > from_bitdepth) {
    //     float diff = (float)target_bitdepth / CFG_MOD_COLOR_MAX_BITDEPTH;
    // } else {
    //     return *self;
    // }
}

color_t color_bitdepth_convert(color_t *self, bitdepth_t target_bitdepth) {
    return color_bitdepth_convert_from(self, CFG_MOD_COLOR_MAX_BITDEPTH, target_bitdepth);
}

bool color_equals(color_t c1, color_t c2) {
    return c1 == c2;
}

bool color_is_visible(color_t c1) {
    if (CFG_MOD_COLOR_MAX_BITDEPTH > 24) {
        
    } else {
        return true;
    }
}

void color_set_mono_threshold(color_t threshold) {
    MONO_THRESHOLD = threshold;
}

void nullable_color_set(nullable_color_t *nullable, color_t value) {
    nullable_set(nullable, bitdepth_to_datatype(CFG_MOD_COLOR_MAX_BITDEPTH), value);
}

static color_ch_t __scale_color_ch(color_ch_t ch, color_ch_t max) {
    return (color_ch_t)(((float)ch / max) * COLOR_CH_MAX);
}

static color_ch_t __parse_color_ch(color_t color, slen_t start, slen_t len) {
    return __scale_color_ch((color >> start) & len, len);
}

#define __scale_color_ch(_ch, _max) (color_ch_t)(((float)_ch / _max) * COLOR_CH_MAX);

#define __parse_color_ch(_color, _start, _len) __scale_color_ch((((_color) >> _start) & _len), _len)

code_t color_get_channels(color_t *self, color_channels_t *out_channels, color_mode_t color_mode) {
    // TODO: implement remaining color modes
    if (color_mode == COLOR_MODE_RGB888) {
        out_channels->r = (*self >> 16) & __COLOR_CHANNEL_MAX_8;
        out_channels->g = (*self >> 8) & __COLOR_CHANNEL_MAX_8;
        out_channels->b = *self & __COLOR_CHANNEL_MAX_8;
        out_channels->a = 255;
    } else if (color_mode == COLOR_MODE_RGB565) {
        out_channels->r = __parse_color_ch(*self, 11, __COLOR_CHANNEL_MAX_5);
        out_channels->g = __parse_color_ch(*self, 5, __COLOR_CHANNEL_MAX_6);
        out_channels->b = __parse_color_ch(*self, 0, __COLOR_CHANNEL_MAX_5);
        // out_channels->r = (*self >> 11) & 0x1F;
        // out_channels->g = (*self >> 5) & 0x3F;
        // out_channels->b = *self & 0x1F;
        out_channels->a = 255;
    } else if (color_mode == COLOR_MODE_RGB444) {
        out_channels->r = (*self >> 8) & __COLOR_CHANNEL_MAX_4;
        out_channels->g = (*self >> 4) & __COLOR_CHANNEL_MAX_4;
        out_channels->b = *self & __COLOR_CHANNEL_MAX_4;
        out_channels->a = 255;
    } else {
        return error(CODE_INVALID_OPTION, "invalid or unimplemented color_mode: %u", color_mode);
    }
    return CODE_SUCCESS;
}

code_t color_channels_to_color(color_channels_t *channels, color_t *out_color, color_mode_t color_mode) {
    // TODO: implement remaining color modes
    *out_color = RGBA(channels->r, channels->g, channels->b, channels->a);
    return CODE_SUCCESS;
    
    // if (color_mode == COLOR_MODE_RGB888) {
    //     *out_color = (channels->r << 16) | (channels->g << 8) | channels->b;
    // } else if (color_mode == COLOR_MODE_RGB565) {
    //     *out_color = ((channels->r & 0x1F) << 11) | ((channels->g & 0x3F) << 5) | (channels->b & 0x1F);
    // } else if (color_mode == COLOR_MODE_RGB444) {
    //     *out_color = ((channels->r & 0x0F) << 8) | ((channels->g & 0x0F) << 4) | (channels->b & 0x0F);
    // } else {
    //     return error(CODE_INVALID_OPTION, "invalid or unimplemented color_mode: %u", color_mode);
    // }
    // return CODE_SUCCESS;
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
    if (color_channels_to_color(&color, &result, color_mode) < CODE_SUCCESS) {
        return COLOR_EMPTY;
    }
    return result;
}
#endif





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

    bitdepth_t bd = color_mode_bitdepth(config->color_mode);
    palette->color_datatype = bitdepth_to_datatype(bd);
    palette->index_datatype = config->index_datatype;

    arraylist_config_t list_config = ARRAYLIST_CONFIG();
    list_config.item_type.datatype = palette->color_datatype;
    list_config.item_type.size_hint = datatype_get_size(palette->color_datatype, 0, NULL);
    list_config.init_capacity = config->init_count;

    if (config->init_colors == NULL) {
        list_config.item_init.prealloc = true;
    } else {
        *list_config.item_init.values = config->init_colors;
    }
    arraylist_init(&palette->colors, &list_config);
}

len_t color_palette_add(color_palette_t *palette, color_t color) {
    return arraylist_add(&palette->colors, &color);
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