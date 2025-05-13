#pragma once


#include "t3/core.h"
#include "t3/gui/canvas.h"
#include "t3/gui/theme.h"



#if OS_CAPS(GUI_CORE)

#ifndef GUI_MODE_DEFAULT
#define GUI_MODE_DEFAULT GUI_MODE_IMMEDIATE
#endif

typedef struct __gui_engine gui_engine_t;
typedef struct __gui_scene gui_scene_t;

typedef code_t (*gui_scene_handler_t)(gui_scene_t *scene);

typedef enum {
    GUI_MODE_IMMEDIATE,
    GUI_MODE_RETAINED,
} gui_mode_t;

typedef struct {
    gui_mode_t mode;
    impl_t impl;
} gui_interface_t;

//======== GUI_SCENE ========//
typedef struct __gui_scene {
    impl_t impl;
    char *name;
    gui_color_theme_t *theme;
    gui_engine_t *engine;
    bounds2_t bounds;
    gui_scene_handler_t on_scene_enter;
    gui_scene_handler_t on_scene_exit;
    gui_scene_handler_t on_scene_draw;
    gui_scene_handler_t on_scene_update;
    gui_scene_handler_t on_scene_dispose;
} gui_scene_t;

typedef struct __gui_engine {
    gui_interface_t *iface;
    canvas_t *canvas;
    gui_scene_t *scene;
    struct {
        // user callbacks for injecting global behavior before/after drawing a scene,
        // such as drawing a background or overlay, or handling global input
        gui_scene_handler_t on_before_scene_draw;
        gui_scene_handler_t on_after_scene_draw;
    } user_callbacks;
} gui_engine_t;


void gui_interface_init(gui_interface_t *self, gui_mode_t mode);

code_t gui_engine_init(gui_engine_t *self, gui_interface_t *iface, canvas_t *canvas, gui_scene_t *initial_scene);
code_t gui_engine_update(gui_engine_t *self);
code_t gui_engine_draw(gui_engine_t *self);
void gui_engine_dispose(gui_engine_t *self);
code_t gui_engine_set_scene(gui_engine_t *self, gui_scene_t *scene);

code_t gui_scene_init(gui_scene_t *self, char *name, gui_color_theme_t *theme, gui_scene_handler_t on_scene_enter,
    gui_scene_handler_t on_scene_exit, gui_scene_handler_t on_scene_update, gui_scene_handler_t on_scene_draw,
    gui_scene_handler_t on_scene_dispose);
bool gui_scene_is_active(gui_scene_t *self);

#endif