#pragma once


#include "t3/core.h"
#include "t3/gui/core.h"
#include "t3/gui/theme.h"
#include "t3/gui/immediate.h"
#include "t3/gui/tyui/toggle.h"
#include "t3/gui/tyui/slider.h"
#include "t3/gui/tyui/messagebox.h"
#include "t3/gui/tyui/button.h"
#include "t3/gui/tyui/label.h"


#if OS_CAPS(GUI_TYUI)


typedef struct __tyui_scene tyui_scene_t;
typedef struct __tyui_interface tyui_interface_t;

typedef code_t (*tyui_scene_handler_t)(tyui_scene_t *scene);
#if OS_CAPS(GUI_INPUT)
typedef gui_input_handler_result_t (*tyui_scene_input_handler_fn)(tyui_scene_t *scene, gui_input_mgr_t *input_mgr);
#endif

typedef struct {
    gui_theme_t base;
    tyui_toggle_theme_t toggle;
    tyui_slider_theme_t slider;
    tyui_messagebox_theme_t messagebox;
    tyui_button_theme_t button;
} tyui_theme_t;
#define TYUI_THEME_DARK \
    .base = GUI_THEME(DARK), \
    .toggle = TYUI_TOGGLE_THEME(DARK), \
    .slider = TYUI_SLIDER_THEME(DARK), \
    .messagebox = TYUI_MESSAGEBOX_THEME(DARK), \
    .button = TYUI_BUTTON_THEME(DARK)
#define TYUI_THEME(_name, ...) CONFIG(tyui_theme_t, TYUI_THEME_##_name OPT_VARGS(__VA_ARGS__))
#define TYUI_THEME_DEFAULT(...) TYUI_THEME(DARK OPT_VARGS(__VA_ARGS__))


typedef struct __tyui_interface {
    gui_interface_immediate_t base;
} tyui_interface_t;


typedef struct __tyui_scene {
    gui_scene_immediate_t base;
    tyui_interface_t *iface;
    tyui_scene_handler_t on_scene_enter;
    tyui_scene_handler_t on_scene_exit;
    tyui_scene_handler_t on_scene_draw;
    tyui_scene_handler_t on_scene_update;
    tyui_scene_handler_t on_scene_dispose;
#if OS_CAPS(GUI_INPUT)
    tyui_scene_input_handler_fn on_scene_handle_input;
#endif
} tyui_scene_t;

typedef struct {
    tyui_theme_t *theme; // theme for the scene
    tyui_scene_handler_t on_scene_enter;
    tyui_scene_handler_t on_scene_exit;
    tyui_scene_handler_t on_scene_draw;
    tyui_scene_handler_t on_scene_update;
    tyui_scene_handler_t on_scene_dispose;
#if OS_CAPS(GUI_INPUT)
    tyui_scene_input_handler_fn on_scene_handle_input;
#endif
} tyui_scene_config_t;
#if OS_CAPS(GUI_INPUT)
#define __TYUI_SCENE_CONFIG_INPUT_DEFAULT \
    .on_scene_handle_input = NULL
#else
#define __TYUI_SCENE_CONFIG_INPUT_DEFAULT
#endif
#define TYUI_SCENE_CONFIG_DEFAULT \
    .theme = NULL, \
    .on_scene_enter = NULL, \
    .on_scene_exit = NULL, \
    .on_scene_draw = NULL, \
    .on_scene_update = NULL, \
    .on_scene_dispose = NULL, \
    __TYUI_SCENE_CONFIG_INPUT_DEFAULT
#define TYUI_SCENE_CONFIG(...) CONFIG(tyui_scene_config_t, TYUI_SCENE_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))


code_t tyui_init(tyui_interface_t *iface, canvas_t *canvas);
code_t tyui_scene_init(tyui_scene_t *self, tyui_interface_t *iface, char *name, tyui_scene_config_t *config);

#endif