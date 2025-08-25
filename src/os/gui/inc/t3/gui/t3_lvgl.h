#pragma once


#include "t3/gui/core.h"
#include "t3/gui/retained.h"


#if OS_CAPS(GUI_LVGL)

#include "lvgl.h"

typedef struct {
    gui_interface_retained_t base;
} lvgl_interface_t;

typedef struct {
    gui_scene_retained_t base;
    
} lvgl_scene_t;


code_t lvgl_init(lvgl_interface_t *interface, canvas_t *canvas, ibuf_t *draw_bufs[3]);

#endif