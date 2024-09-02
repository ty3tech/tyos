#pragma once


#include "t3/core.h"
#include "t3/props.h"
#include "t3/math.h"
#include "t3/math2d.h"
#include "t3/time.h"
#include "t3/gui/color.h"
#include "t3/gui/canvas.h"
#include "t3/gui/fonts.h"


struct __gui_scene;



typedef enum {
    ELEMENT_TYPE_BASE,
    ELEMENT_TYPE_CONTAINER,
    ELEMENT_TYPE_SHAPE,
    ELEMENT_TYPE_LABEL,
    ELEMENT_TYPE_COUNT,
} element_type_t;


typedef struct {
    spacing_t size;
    color_t color;
    border_placement_t placement;
    border_style_t style;
} gui_border_t;

typedef struct __gui_element {
    debug_name();
    id32_t id;
    element_type_t element_type;
    bounds2_t bounds_rel;
    bounds2_t bounds_abs;
    bool is_visible;
    bool is_valid;
    struct __gui_scene *scene;
    struct __gui_element *parent;
    impl_t impl;
    color_t *bg_color;
    gui_border_t *border;
    void (*update)(struct __gui_element *self);
    void (*draw)(struct __gui_element *self);
    void (*dispose)(struct __gui_element *self);
} gui_element_t;

typedef struct {
    char *name;
    element_type_t element_type;
    bounds2_t bounds;
    color_t *bg_color;
    bool is_visible;
    gui_border_t *border;
    gui_element_t *parent;
    struct __gui_scene *scene;
    void *impl;
    void (*draw)(struct __gui_element *self);
    void (*update)(struct __gui_element *self);
    void (*dispose)(struct __gui_element *self);
} gui_params_t;




typedef struct {
    gui_element_t base;
    gui_element_t **children;
    len_t child_count;
    impl_t impl;
} gui_container_t;

typedef struct {
    gui_params_t base;
    impl_t impl;
} container_params_t;


typedef struct {
    gui_container_t base;
    shape_t shape;
} gui_shape_t;

typedef struct {
    container_params_t base;
    shape_t shape;
} shape_params_t;


typedef struct {
    gui_element_t base;
    const char *text;
    prop_t *text_prop;
    font_t *font;
    font_size_t font_size;
    color_t text_color;
    bounds2_t text_bounds;
    text_wrap_t text_wrap;
} gui_label_t;

typedef struct {
    gui_params_t base;
    const char *text;
    prop_t *text_prop;
    font_t *font;
    font_size_t font_size;
    color_t text_color;
    text_wrap_t text_wrap;
} label_params_t;


typedef struct __gui_scene {
    canvas_t *canvas;
    gui_container_t root;
    gui_element_t *active_element;
    stopwatch_t *clk;
    bool is_valid;
} gui_scene_t;







const extern gui_params_t gui_params_def;
const extern label_params_t label_params_def;
const extern shape_params_t shape_params_def;



void gui_element_init(gui_element_t *self, gui_params_t *params);

void gui_label_init(gui_label_t *self, label_params_t *params);

void gui_shape_init(gui_shape_t *self, shape_params_t *params);


void gui_container_init(gui_container_t *self, container_params_t *params);
void gui_container_add_child(gui_container_t *self, gui_element_t *child);

void gui_scene_init(gui_scene_t *scene, canvas_t *canvas, stopwatch_t *clk);
void gui_scene_update(gui_scene_t *self);
void gui_scene_draw(gui_scene_t *self);

gui_border_t gui_border_uniform(dim_t size, color_t color, border_placement_t placement, border_style_t style);