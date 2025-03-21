#pragma once

#include "t3/gui/fonts.h"
#include "t3/gui/fonts/font_id.h"
#include "t3/gui/fonts/font_family.h"


#if OS_CAPS(GUI_FONTS)

#define FONT_LIST_TOTAL_BYTES %TOTAL_BYTES%


%FONT_DECLS%

%FAM_DECLS%


extern const font_t *font_list[FONT_ID_COUNT];
extern const font_family_t *font_family_list[FONT_FAMILY_COUNT];

#endif