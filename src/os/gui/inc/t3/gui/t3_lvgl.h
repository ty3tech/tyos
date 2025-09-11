#pragma once


#include "t3/gui/core.h"
#include "t3/gui/retained.h"
#include "t3/gui/canvas.h"


#if OS_CAPS(GUI_LVGL)

#include "lvgl.h"

typedef struct __lvgl_scene lvgl_scene_t;
typedef struct __lvgl_interface lvgl_interface_t;

typedef code_t (*lvgl_scene_fn)(lvgl_scene_t *scene);
typedef gui_input_handler_result_t (*lvgl_input_fn)(lvgl_scene_t *scene, gui_input_mgr_t *input_mgr);

typedef struct __lvgl_interface {
    gui_interface_retained_t base;
    lv_display_t *lv_display;
    ibuf_t *draw_bufs[3];
    bool is_draw_pending;
} lvgl_interface_t;

typedef struct __lvgl_scene {
    gui_scene_retained_t base;
    lvgl_interface_t *iface;
    lvgl_scene_fn on_update;
    lvgl_scene_fn on_draw;
    lvgl_scene_fn on_enter;
    lvgl_scene_fn on_exit;
    lvgl_scene_fn on_dispose;
    lvgl_input_fn handle_input;
} lvgl_scene_t;

typedef struct {
    gui_scene_config_t base;
    gui_theme_t *theme;
    lvgl_scene_fn scene_draw_handler;
    lvgl_scene_fn scene_update_handler;
    lvgl_scene_fn scene_enter_handler;
    lvgl_scene_fn scene_exit_handler;
    lvgl_scene_fn scene_dispose_handler;
    lvgl_input_fn scene_input_handler;
} lvgl_scene_config_t;
#define LVGL_SCENE_CONFIG_DEFAULT \
    .theme = NULL, \
    .scene_draw_handler = NULL, \
    .scene_update_handler = NULL, \
    .scene_enter_handler = NULL, \
    .scene_exit_handler = NULL, \
    .scene_dispose_handler = NULL, \
    .scene_input_handler = NULL
#define LVGL_SCENE_CONFIG(...) CONFIG(lvgl_scene_config_t, LVGL_SCENE_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))


typedef struct {
    lv_canvas_t *canvas;
    void (*draw_circle)(canvas_t *self, pt1_t x0, pt1_t y0, dim_t r, color_t color, dim_t thickness);
} lvgl_canvas_t;

code_t lvgl_init(lvgl_interface_t *interface, ibuf_t *draw_bufs[3]);
code_t lvgl_display_create(lvgl_interface_t *interface, drawing_surface_t *surface, lv_display_t **out_lv_display);

// code_t lvgl_canvas_init(lvgl_interface_t *iface, icanvas_t **out_canvas);

code_t lvgl_scene_init(lvgl_scene_t *self, lvgl_interface_t *iface, char *name, lvgl_scene_config_t *config);

#endif