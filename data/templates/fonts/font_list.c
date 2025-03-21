#include "t3/gui/fonts.h"
#include "t3/gui/fonts/font_id.h"
#include "t3/gui/fonts/font_list.h"


#if OS_CAPS(GUI_FONTS)

const font_t *font_list[FONT_ID_COUNT] = {
%FONT_LIST%
};

const font_family_t *font_family_list[FONT_FAMILY_COUNT] = {
%FAMILY_LIST%
};

#endif