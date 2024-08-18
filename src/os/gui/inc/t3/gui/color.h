#pragma once


#include "t3/core.h"



// drawing/canvas types
typedef uint32_t color32_t;
typedef uint32_t color24_t;
typedef uint32_t color18_t;
typedef uint16_t color16_t;
typedef uint8_t color8_t;
typedef bool color1_t;

typedef union {
    color1_t color1;
    color8_t color8;
    color16_t color16;
    color16_t color12;
    color18_t color18;
    color24_t color24;
    color32_t color32;
} color_t;

typedef enum {
    BITDEPTH_32 = 32,
    BITDEPTH_24 = 24,
    BITDEPTH_18 = 18,
    BITDEPTH_16 = 16,
    BITDEPTH_12 = 12, // 4096 colors
    BITDEPTH_8 = 8,
    BITDEPTH_3 = 3,
    BITDEPTH_1 = 1,
} bitdepth_t;

typedef enum {
    COLOR_MODE_RGB111, // 3-bit
    COLOR_MODE_RGB444, // 12-bit
    COLOR_MODE_RGB565, // 16-bit
    COLOR_MODE_RGB666, // 18-bit
    COLOR_MODE_RGB888, // 24-bit
    COLOR_MODE_RGBA8888, // 32-bit
    COLOR_MODE_ARGB8888, // 32-bit
} color_mode_t;

typedef struct {
    color_mode_t *modes;
    len_t len;
} color_modes_t;

// typedef unsigned int color_t;

// Color definitions
#define   COLOR16_BLACK   0x0000
#define   COLOR16_BLUE    0x001F
#define   COLOR16_RED     0xF800
#define   COLOR16_GREEN   0x07E0
#define   COLOR16_CYAN    0x07FF
#define   COLOR16_MAGENTA 0xF81F
#define   COLOR16_YELLOW  0xFFE0
#define   COLOR16_WHITE   0xFFFF


// Convert 24-bit color to 16-bit color
#define color565(r, g, b) \
((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)


color_t rgb16(uint8_t r, uint8_t g, uint8_t b);
color_t color16(uint16_t color);
bool color_equals(color_t c1, color_t c2);

len_t color_get_bytes(color_t *color, color_mode_t color_mode, len_t *out_px_cnt, len_t *out_bits_per_px, uint8_t *buf);

bitdepth_t color_mode_bit_depth(color_mode_t color_mode);

bitdepth_t color_mode_get_bitdepth(color_mode_t color_mode);