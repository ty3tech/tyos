#pragma once


#include "t3/core.h"
#include "t3/math.h"
#include "t3/math2d.h"
#include "t3/gui/drawing.h"


struct __display;
struct __frame_buf;

typedef uint16_t display_dim_t;

typedef struct {
    display_dim_t x;
    display_dim_t y;
} px_t;

typedef enum {
    DISPLAY_ROTATION_0 = 0,
    DISPLAY_ROTATION_90 = 1,
    DISPLAY_ROTATION_180 = 2,
    DISPLAY_ROTATION_270 = 3,
} display_rotation_t;

typedef struct {
    
} display_ram_t;