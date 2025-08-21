#pragma once


#include "lvgl.h"
#include "t3/gui/core.h"
#include "t3/gui/retained.h"


typedef struct {
    gui_interface_retained_t base;
} lvgl_interface_t;

typedef struct {
    gui_scene_retained_t base;
    
} lvgl_scene_t;