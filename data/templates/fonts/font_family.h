#pragma once

#include "t3/core.h"

#if OS_CAPS(GUI_FONTS)

typedef enum {
%FONT_FAMILIES%
    FONT_FAMILY_COUNT
} font_family_id_t;


#endif