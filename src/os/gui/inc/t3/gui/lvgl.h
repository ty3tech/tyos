#pragma once


#include "lvgl.h"
#include "t3/gui/core.h"
#include "t3/gui/retained.h"


typedef struct {
    gui_interface_retained_t base;
    lv_disp_draw_buf_t buf;
    lv_disp_drv_t disp_drv;
} lvgl_interface_t;

typedef struct {
    gui_scene_retained_t base;
    
} lvgl_scene_t;


code_t lvgl_init(lvgl_interface_t *interface, canvas_t *canvas, ibuf_t *draw_buf);