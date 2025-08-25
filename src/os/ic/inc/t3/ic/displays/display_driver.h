#pragma once


#include "t3/ic/displays/core.h"


typedef enum {
    DISPLAY_DRIVER_NONE = 0,
    DISPLAY_DRIVER_SSD1306,
    DISPLAY_DRIVER_SSD1309,
    DISPLAY_DRIVER_SSD1351,
    DISPLAY_DRIVER_ST7735,
    DISPLAY_DRIVER_ST7789v2,
    DISPLAY_DRIVER_CUSTOM,
} display_driver_type_t;