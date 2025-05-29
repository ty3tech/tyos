#pragma once


#include "t3/core.h"
#include "t3/math2d.h"
#include "t3/containers/arraylist.h"


#if OS_CAPS(GUI_COLOR)


typedef uint32_t color32_t;
typedef uint32_t color24_t;
typedef uint32_t color18_t;
typedef uint16_t color16_t;
typedef uint8_t color8_t;
typedef bool color1_t;
typedef uint8_t color_ch_t;

#define COLOR_CH_MIN 0
#define COLOR_CH_MAX 255
#define COLOR_EMPTY 0

#define __COLOR_CHANNEL_MAX_8 255
#define __COLOR_CHANNEL_MAX_6 63
#define __COLOR_CHANNEL_MAX_5 31
#define __COLOR_CHANNEL_MAX_4 15
#define __COLOR_CHANNEL_MAX_1 1

#define __COLOR_MONO_THRESHOLD_1 1
#define __COLOR_MONO_THRESHOLD_5 3  
#define __COLOR_MONO_THRESHOLD_6 5

#define __COLOR_CONVERT_FACTOR_4 17
#define __COLOR_CONVERT_FACTOR_5 8
#define __COLOR_CONVERT_FACTOR_6 4

#if CFG_MOD_COLOR_MAX_BITDEPTH >= 32
#define color_tr color32_t
#define __COLOR_MODE_NATIVE COLOR_MODE_RGBA8888
#define __COLOR_CONVERT_NATIVE __RGBA32
#define __COLOR_MONO_THRESHOLD_8 16  
#elif CFG_MOD_COLOR_MAX_BITDEPTH >= 16
#define color_tr color16_t
#define __COLOR_MODE_NATIVE COLOR_MODE_RGB565
#define __COLOR_CONVERT_NATIVE __RGB565

#elif CFG_MOD_COLOR_MAX_BITDEPTH >= 8
#define color_tr color8_t
#define __COLOR_MODE_NATIVE COLOR_MODE_GS111
#define __COLOR_CONVERT_NATIVE __RGB111
#elif CFG_MOD_COLOR_MAX_BITDEPTH >= 1
#define color_tr color1_t
#define __COLOR_MODE_NATIVE COLOR_MODE_MONO
#define __COLOR_CONVERT_NATIVE __MONO
#define __COLOR_MONO_THRESHOLD_1 1
#else
#pragma error "CFG_MOD_COLOR_MAX_BITDEPTH is not set to a valid value"
#endif


typedef color_tr color_t;




// TODO: these macros shouldn't be called by the user, they are for internal use only
// but moved here so that the below macros could leverage them...
// color conversion happens automatically, so the user should never need to call these directly
// and if they do, may end up with incorrect colors

// TODO: needs testing
#define __MONO(r, g, b) \
((r > __COLOR_MONO_THRESHOLD_8) || (g > __COLOR_MONO_THRESHOLD_8) || (b > __COLOR_MONO_THRESHOLD_8))

#define __RGB111(r, g, b) \
((r > __COLOR_MONO_THRESHOLD_8) << 2) | ((g > __COLOR_MONO_THRESHOLD_8) << 1) | (b > __COLOR_MONO_THRESHOLD_8)

#define __RGB444(r, g, b) \
(((r / __COLOR_CONVERT_FACTOR_6) & 0xf) << 8) | (((g / __COLOR_CONVERT_FACTOR_6) & 0xf) << 4) | ((b / __COLOR_CONVERT_FACTOR_6) & 0xf)

// rrrrrggg gggbbbbb
#define __RGB565(r, g, b) \
(((r / __COLOR_CONVERT_FACTOR_5) & __COLOR_CHANNEL_MAX_5) << 11) | (((g / __COLOR_CONVERT_FACTOR_6) & __COLOR_CHANNEL_MAX_6) << 5) | (((b / __COLOR_CONVERT_FACTOR_5) & __COLOR_CHANNEL_MAX_5))

#define __BGR565(b, g, r) \
(((b / __COLOR_CONVERT_FACTOR_5) & 0xF8) << 8) | (((g / __COLOR_CONVERT_FACTOR_6) & 0xFC) << 3) | ((r / __COLOR_CONVERT_FACTOR_5) >> 3)

#define __RGB666(r, g, b) \
(((r / __COLOR_CONVERT_FACTOR_6) & 0xFC) << 10) | (((g / __COLOR_CONVERT_FACTOR_6) & 0xFC) << 4) | ((b / __COLOR_CONVERT_FACTOR_6) >> 2)

#define __BGR666(b, g, r) \
(((b / __COLOR_CONVERT_FACTOR_6) & 0xFC) << 10) | (((g / __COLOR_CONVERT_FACTOR_6) & 0xFC) << 4) | ((r / __COLOR_CONVERT_FACTOR_6) >> 2)

#define __RGB888(r, g, b) \
((r << 16) | (g << 8) | b)

#define __BGR888(b, g, r) \
((b << 16) | (g << 8) | r)

#define __ARGB32(_a, _r, _g, _b) \
(__RGB888(_r, _g, _b) | (_a << 24))

#define __RGBA32(_r, _g, _b, _a) \
(__RGB888(_r, _g, _b) << 8 | _a)


#define __RGB32(_r, _g, _b) ((color_t)__RGBA32(_r, _g, _b, __COLOR_CHANNEL_MAX_8))
#define __RGB24(_r, _g, _b) ((color_t)__RGB888(_r, _g, _b))
#define __RGB18(_r, _g, _b) ((color_t)__RGB666(_r, _g, _b))
#define __RGB16(_r, _g, _b) ((color_t)__RGB565(_r, _g, _b))
#define __RGB12(_r, _g, _b) ((color_t)__RGB444(_r, _g, _b))
#define __RGB8(_r, _g, _b) ((color_t)__RGB111(_r, _g, _b))
#define __RGB1(_r, _g, _b) ((color_t)(_r || _g || _b))


#if CFG_MOD_COLOR_MAX_BITDEPTH > 24
#define RGB(_r, _g, _b) __RGB32(_r, _g, _b)
#define RGBA(_r, _g, _b, _a) ((color_t)__RGBA32(_r, _g, _b, _a))
#define ARGB(_a, _r, _g, _b) ((color_t)__ARGB32(_a, _r, _g, _b))
#elif CFG_MOD_COLOR_MAX_BITDEPTH > 18
#define RGB(_r, _g, _b) __RGB24(_r, _g, _b)
#define RGBA(_r, _g, _b, _a) ((color_t)__RGB24(_r, _g, _b))
#define ARGB(_a, _r, _g, _b) ((color_t)__RGB24(_r, _g, _b))
#elif CFG_MOD_COLOR_MAX_BITDEPTH > 16
#define RGB(_r, _g, _b) __RGB18(_r, _g, _b)
#define RGBA(_r, _g, _b, _a) ((color_t)__RGB18(_r, _g, _b))
#define ARGB(_a, _r, _g, _b) ((color_t)__RGB18(_r, _g, _b))
#elif CFG_MOD_COLOR_MAX_BITDEPTH > 12
#define RGB(_r, _g, _b) __RGB16(_r, _g, _b)
#define RGBA(_r, _g, _b, _a) ((color_t)__RGB16(_r, _g, _b))
#define ARGB(_a, _r, _g, _b) ((color_t)__RGB16(_r, _g, _b))
#elif CFG_MOD_COLOR_MAX_BITDEPTH > 8
#define RGB(_r, _g, _b) __RGB12(_r, _g, _b)
#define RGBA(_r, _g, _b, _a) ((color_t)__RGB12(_r, _g, _b))
#define ARGB(_a, _r, _g, _b) ((color_t)__RGB12(_r, _g, _b))
#elif CFG_MOD_COLOR_MAX_BITDEPTH > 3
#define RGB(_r, _g, _b) __RGB8(_r, _g, _b)
#define RGBA(_r, _g, _b, _a) ((color_t)__RGB8(_r, _g, _b))
#define ARGB(_a, _r, _g, _b) ((color_t)__RGB8(_r, _g, _b))
#else
#define RGB(_r, _g, _b) __RGB1(_r, _g, _b)
#define RGBA(_r, _g, _b, _a) ((color_t)__RGB1(_r, _g, _b))
#define ARGB(_a, _r, _g, _b) ((color_t)__RGB1(_r, _g, _b))
#endif

#define GRAYSCALE(_amt) RGB(_amt, _amt, _amt)
// TODO: assume COLOR32 format is RGBA??
#define COLOR32(_color32) RGBA(_color32 >> 24 & 0xFF, _color32 >> 16 & 0xFF, _color32 >> 8 & 0xFF, _color32 & 0xFF)
// TODO: are these useful?
#define COLOR24(_color24) RGB(_color24 >> 16 & 0xFF, _color24 >> 8 & 0xFF, _color24 & 0xFF)
#define COLOR18(_color18) RGB(_color18 >> 12 & 0x3f, _color18 >> 6 & 0x3f, _color18 & 0x3f)
#define COLOR16(_color16) RGB(_color16 >> 11 & 0x1f, _color16 >> 5 & 0x3f, _color16 & 0x1f)
#define COLOR12(_color12) RGB(_color12 >> 8 & 0xf, _color12 >> 4 & 0xf, _color12 & 0xf)
#define COLOR8(_color8) RGB(_color8 >> 5 & 0x7, _color8 >> 2 & 0x7, _color8 & 0x3)
#define COLOR1(_color1) RGB(_color1, _color1, _color1)

#define COLOR_WHITE RGB(255, 255, 255)
#define COLOR_BLACK RGB(0, 0, 0)
#define COLOR_RED RGB(255, 0, 0)
#define COLOR_GREEN RGB(0, 255, 0)
#define COLOR_BLUE RGB(0, 0, 255)
#define COLOR_YELLOW RGB(255, 255, 0)
#define COLOR_CYAN RGB(0, 255, 255)
#define COLOR_MAGENTA RGB(255, 0, 255)
#define COLOR_GRAY RGB(128, 128, 128)
#define COLOR_LIGHT_GRAY RGB(192, 192, 192)
#define COLOR_DARK_GRAY RGB(64, 64, 64)
#define COLOR_TRANSPARENT RGBA(0, 0, 0, 0)



// drawing/canvas types


// TODO: this union doesn't make much sense as it doesn't automatically convert between types
// typedef union {
//     color1_t color1;
//     color8_t color8;
//     color16_t color16;
//     color16_t color12;
//     color18_t color18;
//     color24_t color24;
//     color32_t color32;
// } color_t;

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
    COLOR_MODE_BGR111, // 3-bit grayscale
    COLOR_MODE_RGB111, // 3-bit grayscale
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

// https://en.wikipedia.org/wiki/Alpha_compositing
typedef enum {
    ALPHA_MODE_NONE,
    ALPHA_MODE_STRAIGHT,
    ALPHA_MODE_PREMULTIPLIED,
} alpha_mode_t;

typedef enum {
    ALPHA_COMPOSITING_NONE,
    ALPHA_COMPOSITING_OVER,
    ALPHA_COMPOSITING_IN,
    ALPHA_COMPOSITING_OUT,
    ALPHA_COMPOSITING_ATOP,
    ALPHA_COMPOSITING_XOR
} alpha_compositing_t;

typedef struct {
    color_mode_t *modes;
    len_t len;
} color_modes_t;

typedef struct {
    datatype_t color_datatype;
    datatype_t index_datatype;
    arraylist_t colors;
} color_palette_t;

typedef struct {
    color_palette_t base;
    len_t len;
    color32_t *colors;
} color32_palette32_t;

typedef struct {
    color_palette_t base;
    mlen_t len;
    color32_t *colors;
} color32_palette16_t;

typedef struct {
    color_palette_t base;
    slen_t len;
    color32_t *colors;
} color32_palette8_t;

typedef struct {
    color_palette_t base;
    len_t len;
    color16_t *colors;
} color16_palette32_t;

typedef struct {
    color_palette_t base;
    mlen_t len;
    color16_t *colors;
} color16_palette16_t;

typedef struct {
    color_palette_t base;
    slen_t len;
    color16_t *colors;
} color16_palette8_t;

typedef struct {
    color_palette_t base;
    mlen_t len;
    color1_t *colors;
} color1_palette16_t;

extern color_t MONO_THRESHOLD;

// const color_t COLORS_WHITE = { .color32 = 0xFFFFFFFF };
// const color_t COLORS_BLACK = { .color32 = 0xFF000000 };

typedef struct {
    color_mode_t color_mode;
    datatype_t color_datatype;
    datatype_t index_datatype;
    len_t init_count;
    void *init_colors;
} color_palette_config_t;

typedef struct {
    color_ch_t r;
    color_ch_t g;
    color_ch_t b;
    color_ch_t a;
} color_channels_t;

#define COLOR_PALETTE_CONFIG_DEFAULTS \
    .color_mode = COLOR_MODE_UNDEFINED, \
    .color_datatype = DATATYPE_UINT32, \
    .index_datatype = DATATYPE_UINT16, \
    .init_count = 0
#define COLOR_PALETTE_CONFIG(...) CONFIG(color_palette_config_t, COLOR_PALETTE_CONFIG_DEFAULTS OPT_VARGS(__VA_ARGS__))


#define color_meets_mono_threshold(color) \
(color >= MONO_THRESHOLD)


#define COLOR_PALETTE(...) 



color_t rgb16(color8_t r, color8_t g, color8_t b);
color_t rgba(color8_t r, color8_t g, color8_t b, color8_t a);
color_t argb(color8_t a, color8_t r, color8_t g, color8_t b);
color_t color16(uint16_t color);
color_t color32(uint32_t color);
bool color_equals(color_t c1, color_t c2);
code_t color_convert(color_t *src_color, color_mode_t src_color_mode, 
    color_mode_t target_color_mode, color_t *out_color);
code_t color_convert_to(color_t *src_color, color_mode_t target_color_mode, color_t *out_color);
code_t color_convert_from(color_t *src_color, color_mode_t src_color_mode, color_t *out_color);
#if OS_CAPS(CORE_RAND)
color_channels_t color_channels_random(bool rand_alpha);
color_t color_random(color_mode_t color_mode);
#endif

len_t color_get_bytes(color_t *color, color_mode_t color_mode, len_t *out_px_cnt, len_t *out_bits_per_px, uint8_t *buf);
len_t color_pack_bytes(color_t *color, color_mode_t color_mode, dim_t total_px, 
    pt1_t px_start, pt1_t *px_offset, uint8_t *px_buf);
bitdepth_t color_mode_bitdepth(color_mode_t color_mode);
void color_set_mono_threshold(color_t threshold);
datatype_t bitdepth_to_datatype(bitdepth_t bd);
void nullable_color_set(nullable_color_t *self, color_t value);

code_t color_get_channels(color_t *self, color_mode_t color_mode, color_channels_t *out_channels);
code_t color_channels_convert(color_channels_t *channels, color_mode_t color_mode, color_t *out_color);
code_t color_channels_composite(color_channels_t *color_a, color_channels_t *color_b, 
    alpha_mode_t alpha_mode_a, alpha_mode_t alpha_mode_b, alpha_compositing_t compositing_op, 
    color_channels_t *out_color);

color_palette_t *color_palette_create(color_palette_config_t *config);
code_t color_palette_init(color_palette_t *palette, color_palette_config_t *config);
color_t color_bitdepth_convert(color_t *self, bitdepth_t target_bitdepth);

#endif