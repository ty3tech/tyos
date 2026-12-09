#pragma once


#include "t3/core.h"
#include "t3/gui/canvas.h"
#include "t3/gui/color.h"
#include "t3/gui/theme.h"
#include "t3/gui/input.h"



#if OS_CAPS(GUI_CORE)

#ifndef GUI_MODE_DEFAULT
#define GUI_MODE_DEFAULT GUI_MODE_RETAINED
#endif

typedef struct __gui_engine gui_engine_t;
typedef struct __gui_scene gui_scene_t;

typedef code_t (*gui_scene_handler_t)(gui_scene_t *scene);
#if OS_CAPS(GUI_INPUT)
typedef gui_input_handler_result_t (*gui_scene_input_handler_fn)(gui_scene_t *scene, gui_input_mgr_t *input_mgr);
typedef gui_input_handler_result_t (*gui_engine_input_handler_fn)(gui_engine_t *engine, gui_input_mgr_t *input_mgr);
#endif

typedef enum {
    GUI_MODE_IMMEDIATE,
    GUI_MODE_RETAINED,
} gui_mode_t;

typedef enum {
    GUI_ENGINE_FLAG_NONE = 0,
} gui_engine_flag_t;

typedef enum {
    GUI_IMPL_NONE,
#if OS_CAPS(GUI_TYUI)
    GUI_IMPL_TYUI,
#endif
#if OS_CAPS(GUI_NUKLEAR)
    GUI_IMPL_NUKLEAR,
#endif
#if OS_CAPS(GUI_ELEMENTS)
    GUI_IMPL_ELEMENTS,
#endif
#if OS_CAPS(GUI_LVGL)
    GUI_IMPL_LVGL,
#endif
    GUI_IMPL_CUSTOM,
} gui_impl_t;

typedef struct __gui_interface {
    gui_mode_t mode;
    gui_impl_t impl_type;
    impl_t impl;
    void (*dispose)(struct __gui_interface *iface);
} gui_interface_t;

//======== GUI_SCENE ========//
typedef struct __gui_scene {
    impl_t impl;
    char *name;
    gui_theme_t *theme;
    gui_engine_t *engine;
    gui_impl_t gui_type;
    bounds2_t bounds;
    gui_scene_handler_t on_scene_enter;
    gui_scene_handler_t on_scene_exit;
    gui_scene_handler_t on_scene_draw;
    gui_scene_handler_t on_scene_update;
    gui_scene_handler_t on_scene_dispose;
#if OS_CAPS(GUI_INPUT)
    gui_scene_input_handler_fn on_scene_handle_input;
#endif
} gui_scene_t;

typedef struct {
    gui_impl_t gui_type;
    gui_theme_t *theme;
    gui_scene_handler_t on_scene_enter;
    gui_scene_handler_t on_scene_exit;
    gui_scene_handler_t on_scene_draw;
    gui_scene_handler_t on_scene_update;
    gui_scene_handler_t on_scene_dispose;
#if OS_CAPS(GUI_INPUT)
    gui_scene_input_handler_fn on_scene_handle_input;
#endif
    // optional, to specify less than the full display bounds for the scene to be rendered
    // if left unset, the scene will use the full canvas bounds
    bounds2_t bounds;
    impl_t impl; // implementation-specific data, can be used to store additional state or context for the scene
} gui_scene_config_t;
#if OS_CAPS(GUI_INPUT)
#define __GUI_SCENE_CONFIG_INPUT_DEFAULTS \
    .on_scene_handle_input = NULL,
#else
#define __GUI_SCENE_CONFIG_INPUT_DEFAULTS
#endif
#define GUI_SCENE_CONFIG_DEFAULT \
    .gui_type = GUI_IMPL_CUSTOM, \
    .theme = NULL, \
    .on_scene_enter = NULL, \
    .on_scene_exit = NULL, \
    .on_scene_draw = NULL, \
    .on_scene_update = NULL, \
    .on_scene_dispose = NULL, \
    __GUI_SCENE_CONFIG_INPUT_DEFAULTS \
    .bounds = BOUNDS2_EMPTY, \
    .impl = NULL
#define GUI_SCENE_CONFIG(...) CONFIG(gui_scene_config_t, GUI_SCENE_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))

typedef struct __gui_engine {
    gui_interface_t *iface;
    canvas_t *canvas; // TODO: change this to drawing_surface_t, since canvas is not the only possible surface for it
    gui_scene_t *scene;
    gui_engine_flag_t flags;
#if OS_CAPS(GUI_INPUT)
    gui_input_mgr_t *input_mgr;
#endif
    bool is_locked;
    struct {
        // user callbacks for injecting global behavior before/after drawing a scene,
        // such as drawing a background or overlay, or handling global input
        gui_scene_handler_t on_begin_scene;
        gui_scene_handler_t on_before_scene_draw;
        gui_scene_handler_t on_after_scene_draw;
#if OS_CAPS(GUI_INPUT)
        gui_engine_input_handler_fn on_handle_input;
#endif
        gui_scene_handler_t on_end_scene;
        // are all of these needed?
        // gui_scene_handler_t on_before_update;
        // gui_scene_handler_t on_after_update;
    } user_callbacks;
} gui_engine_t;

typedef struct {
    gui_scene_handler_t on_begin_scene;
    gui_scene_handler_t on_before_scene_draw;
    gui_scene_handler_t on_after_scene_draw;
    gui_engine_flag_t flags;
#if OS_CAPS(GUI_INPUT)
    gui_engine_input_handler_fn on_handle_input;
#endif
    gui_scene_handler_t on_end_scene;
    gui_scene_t *initial_scene;
#if OS_CAPS(GUI_INPUT)
    gui_input_mgr_t *input_mgr;
#endif
} gui_engine_config_t;
#if OS_CAPS(GUI_INPUT)
#define __GUI_ENGINE_CONFIG_INPUT_DEFAULTS \
    .input_mgr = NULL, \
    .on_handle_input = NULL, \
    .flags = GUI_ENGINE_FLAG_NONE,
#else
#define __GUI_ENGINE_CONFIG_INPUT_DEFAULTS
#endif
#define GUI_ENGINE_CONFIG_DEFAULT \
    .on_before_scene_draw = NULL, \
    .on_after_scene_draw = NULL, \
    __GUI_ENGINE_CONFIG_INPUT_DEFAULTS \
    .initial_scene = NULL
#define GUI_ENGINE_CONFIG(...) CONFIG(gui_engine_config_t, GUI_ENGINE_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))


void gui_interface_init(gui_interface_t *self, gui_mode_t mode);

// TODO: gui_engine should take a drawing_surface, not canvas since that's not the only possible surface for it
code_t gui_engine_init(gui_engine_t *self, gui_interface_t *iface, canvas_t *canvas, gui_engine_config_t *config);
#if OS_CAPS(GUI_INPUT)
code_t gui_engine_set_input_mgr(gui_engine_t *self, gui_input_mgr_t *input_mgr);
code_t gui_engine_add_input_handler(gui_engine_t *self, gui_input_handler_t *handler);
code_t gui_engine_remove_input_handler(gui_engine_t *self, gui_input_handler_t *handler);
#endif
code_t gui_engine_update(gui_engine_t *self);
code_t gui_engine_draw(gui_engine_t *self);
code_t gui_engine_lock(gui_engine_t *self);
code_t gui_engine_unlock(gui_engine_t *self);
code_t gui_engine_dispose(gui_engine_t *self);
code_t gui_engine_set_scene(gui_engine_t *self, gui_scene_t *scene);

code_t gui_scene_init(gui_scene_t *self, char *name, gui_scene_config_t *config);
bool gui_scene_is_active(gui_scene_t *self);
canvas_t *gui_scene_get_canvas(gui_scene_t *self);
code_t gui_scene_set_engine(gui_scene_t *self, gui_engine_t *engine);
code_t gui_scene_set_bounds(gui_scene_t *self, bounds2_t *bounds);
code_t gui_scene_dispose(gui_scene_t *self);

#endif