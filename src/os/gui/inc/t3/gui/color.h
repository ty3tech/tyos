#pragma once


#include "t3/core.h"
#include "t3/math2d.h"


#if OS_CAPS(GUI_COLOR)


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

#if OS_CAPS(CORE_NULLABLE)
typedef struct {
    bool has_value;
    color_t value;
} nullable_color_t;
#endif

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
    COLOR_MODE_UNDEFINED,
    COLOR_MODE_MONO, // 1-bit
    COLOR_MODE_GS111, // 3-bit grayscale
    COLOR_MODE_RGB444, // 12-bit
    COLOR_MODE_RGB565, // 16-bit
    COLOR_MODE_RGB666, // 18-bit
    COLOR_MODE_RGB888, // 24-bit
    COLOR_MODE_RGBA8888, // 32-bit
    COLOR_MODE_ARGB8888, // 32-bit
    COLOR_MODE_BGR444, // 12-bit
    COLOR_MODE_BGR565, // 16-bit
    COLOR_MODE_BGR666, // 18-bit
    COLOR_MODE_BGR888, // 24-bit
    COLOR_MODE_BGRA8888, // 32-bit
    COLOR_MODE_ABGR8888, // 32-bit
} color_mode_t;

typedef struct {
    color_mode_t *modes;
    len_t len;
} color_modes_t;

typedef struct {
    color_t *colors;
    len_t len;
} color_palette_t;


extern color_t MONO_THRESHOLD;

// const color_t COLORS_WHITE = { .color32 = 0xFFFFFFFF };
// const color_t COLORS_BLACK = { .color32 = 0xFF000000 };




#define color_meets_mono_threshold(color) \
(color.color32 >= MONO_THRESHOLD.color32)



color_t rgb16(color8_t r, color8_t g, color8_t b);
color_t rgba(color8_t r, color8_t g, color8_t b, color8_t a);
color_t argb(color8_t a, color8_t r, color8_t g, color8_t b);
color_t color16(uint16_t color);
color_t color32(uint32_t color);
bool color_equals(color_t c1, color_t c2);

len_t color_get_bytes(color_t *color, color_mode_t color_mode, len_t *out_px_cnt, len_t *out_bits_per_px, uint8_t *buf);
len_t color_pack_bytes(color_t *color, color_mode_t color_mode, dim_t total_px, 
    pt1_t px_start, pt1_t *px_offset, uint8_t *px_buf);
bitdepth_t color_mode_bitdepth(color_mode_t color_mode);
void color_set_mono_threshold(color_t threshold);

#endif