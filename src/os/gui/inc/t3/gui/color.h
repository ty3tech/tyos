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
    color18_t color18;
    color24_t color24;
    color32_t color32;
} color_t;

typedef unsigned char bitdepth_t;
// typedef unsigned int color_t;



// int16_t Color565(int16_t r, int16_t g, int16_t b){           
//   return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
// }

// Convert 24-abit color to 16-abit color
#define color565(r, g, b) \
((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
