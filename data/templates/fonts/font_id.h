#pragma once

#include "t3/core.h"


#if OS_CAPS(GUI_FONTS)


typedef enum {
%FONT_IDS%
    FONT_ID_COUNT
} font_id_t;


#endif