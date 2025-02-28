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


#if CFG_MOD_COLOR_MAX_BITDEPTH >= 32
#define color_tr color32_t
#elif CFG_MOD_COLOR_MAX_BITDEPTH >= 16
#define color_tr color16_t
#elif CFG_MOD_COLOR_MAX_BITDEPTH >= 8
#define color_tr color8_t
#elif CFG_MOD_COLOR_MAX_BITDEPTH >= 1
#define color_tr color1_t
#else
#pragma error "CFG_MOD_COLOR_MAX_BITDEPTH is not set to a valid value"
#endif


typedef color_tr color_t;


// TODO: these macros shouldn't be called by the user, they are for internal use only
// but moved here so that the below macros could leverage them...
// color conversion happens automatically, so the user should never need to call these directly
// and if they do, may end up with incorrect colors

// TODO: needs testing
// #define RGB444(r, g, b) \
// (((r / 2) & 0b1111) << 8) | (((g / 2) & 0b1111) << 4) | ((b / 2) & 0b1111)

#define RGB565(r, g, b) \
((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)

#define BGR565(b, g, r) \
((b & 0xF8) << 8) | ((g & 0xFC) << 3) | (r >> 3)

#define RGB666(r, g, b) \
((r & 0xFC) << 10) | ((g & 0xFC) << 4) | (b >> 2)

#define BGR666(b, g, r) \
((b & 0xFC) << 10) | ((g & 0xFC) << 4) | (r >> 2)

#define RGB888(r, g, b) \
((r << 16) | (g << 8) | b)

#define BGR888(b, g, r) \
((b << 16) | (g << 8) | r)

#define ARGB(_a, _r, _g, _b) ((color_t)RGB888(_r, _g, _b) | (_a << 24))
#define RGBA(_r, _g, _b, _a) ((color_t)(RGB888(_r, _g, _b) << 8) | _a)
#define RGB32(_r, _g, _b) RGBA(_r, _g, _b, 255)
#define RGB24(_r, _g, _b) ((color_t)RGB888(_r, _g, _b))
#define RGB18(_r, _g, _b) ((color_t)RGB666(_r, _g, _b))
#define RGB16(_r, _g, _b) ((color_t)RGB565(_r, _g, _b))
// #define RGB12(_r, _g, _b) ((color_t)RGB444(_r, _g, _b))
// #define RGB8(_r, _g, _b) ((color_t)RGB565(_r, _g, _b))
// #define RGB1(_r, _g, _b) ((color_t)(_r || _g || _b))

#if CFG_MOD_COLOR_MAX_BITDEPTH > 16
#define RGB(_r, _g, _b) RGB32(_r, _g, _b)
#elif CFG_MOD_COLOR_MAX_BITDEPTH > 8
#define RGB(_r, _g, _b) RGB16(_r, _g, _b)
#else
#define RGB(_r, _g, _b) RGB8(_r, _g, _b)
#endif

#define GRAYSCALE(_amt) RGB(_amt, _amt, _amt)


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

len_t color_get_bytes(color_t *color, color_mode_t color_mode, len_t *out_px_cnt, len_t *out_bits_per_px, uint8_t *buf);
len_t color_pack_bytes(color_t *color, color_mode_t color_mode, dim_t total_px, 
    pt1_t px_start, pt1_t *px_offset, uint8_t *px_buf);
bitdepth_t color_mode_bitdepth(color_mode_t color_mode);
void color_set_mono_threshold(color_t threshold);
datatype_t bitdepth_to_datatype(bitdepth_t bd);
void nullable_color_set(nullable_color_t *self, color_t value);

color_palette_t *color_palette_create(color_palette_config_t *config);
code_t color_palette_init(color_palette_t *palette, color_palette_config_t *config);
color_t color_bitdepth_convert(color_t *self, bitdepth_t target_bitdepth);

#endif