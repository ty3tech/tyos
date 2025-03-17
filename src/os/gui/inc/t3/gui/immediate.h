#pragma once


#include "t3/core.h"
#include "t3/props.h"
#include "t3/math.h"
#include "t3/math2d.h"
#include "t3/shapes.h"
#include "t3/core/time.h"
#include "t3/nullable.h"
#include "t3/gui/core.h"
#include "t3/gui/color.h"
#include "t3/gui/canvas.h"
#include "t3/gui/fonts.h"
#include "t3/gui/fonts/ascii.h"



#if OS_CAPS(GUI_CORE)
#if CFG(GUI_MODE) == GUI_MODE_IMMEDIATE

typedef struct __gui_scene_immediate gui_scene_immediate_t;

typedef code_t (*gui_scene_immediate_fn)(gui_scene_immediate_t *scene);

typedef struct {
    gui_interface_t base;
    impl_t impl;
    gui_scene_immediate_fn begin_scene;
    gui_scene_immediate_fn update_scene;
    gui_scene_immediate_fn draw_scene;
    gui_scene_immediate_fn end_scene;
} gui_interface_immediate_t;

//======== GUI_SCENE ========//
typedef struct __gui_scene_immediate {
    gui_scene_t base;
    gui_interface_immediate_t *iface;
    impl_t impl;
} gui_scene_immediate_t;


code_t gui_interface_immediate_init(gui_interface_immediate_t *self, gui_scene_immediate_fn begin_scene, 
    gui_scene_immediate_fn update_scene, gui_scene_immediate_fn draw_scene, gui_scene_immediate_fn end_scene);

code_t gui_scene_immediate_init(gui_scene_immediate_t *self, gui_interface_immediate_t *iface, 
    char *name, gui_color_theme_t *theme, gui_scene_handler_t on_scene_enter,
    gui_scene_handler_t on_scene_exit, gui_scene_handler_t on_scene_update, gui_scene_handler_t on_scene_draw,
    gui_scene_handler_t on_scene_dispose);


#endif
#endif
