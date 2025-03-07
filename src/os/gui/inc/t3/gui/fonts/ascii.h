
#pragma once


#include "t3/gui/ascii_font.h"


#if OS_CAPS(GUI_ASCII_FONTS)


extern font_t ascii_font;


__decl_initializer__(ascii_font);


#endif