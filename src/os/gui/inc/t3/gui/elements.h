#pragma once


#include "t3/core.h"
#include "t3/props.h"
#include "t3/math.h"
#include "t3/math2d.h"
#include "t3/math2df.h"
#include "t3/shapes.h"
#include "t3/core/time.h"
#include "t3/nullable.h"
#include "t3/gui/core.h"
#include "t3/gui/retained.h"
#include "t3/gui/color.h"
#include "t3/gui/canvas.h"
#include "t3/gui/fonts.h"
#include "t3/gui/theme.h"


#if GUI_MODE_DEFAULT == GUI_MODE_RETAINED
#if OS_CAPS(GUI_ELEMENTS)




typedef struct __gui_scene_elements gui_scene_elements_t;

#define GUI_LABEL_TEXT_MAX 64

typedef enum {
    GUI_LAYOUT_MODE_ABSOLUTE,
    GUI_LAYOUT_MODE_RELATIVE,
    GUI_LAYOUT_MODE_STACK,
    GUI_LAYOUT_MODE_GRID,
    GUI_LAYOUT_MODE_FLOW
} gui_layout_mode_t;

typedef struct {
    gui_layout_mode_t mode;

} gui_layout_engine_t;


//======== GUI_STYLE========//
typedef enum {
    ELEMENT_TYPE_BASE,
    ELEMENT_TYPE_CONTAINER,
    ELEMENT_TYPE_SHAPE,
    ELEMENT_TYPE_LABEL,
    ELEMENT_TYPE_SLIDER,
    ELEMENT_TYPE_CUSTOM,
    ELEMENT_TYPE_COUNT,
} gui_element_type_t;

// https://quirksmode.org/css/css2/display.html
typedef enum {
    GUI_STYLE_DISPLAY_INITIAL,
    // display: inline means that the element is displayed inline, inside the current block on the same line. Only when it's between two blocks does the element form an 'anonymous block', that however has the smallest possible width.
    GUI_STYLE_DISPLAY_INLINE,
    // display: block means that the element is displayed as a block, as paragraphs and headers have always been. A block has some whitespace above and below it and tolerates no HTML elements next to it, except when ordered otherwise (by adding a float declaration to another element, for instance).
    GUI_STYLE_DISPLAY_BLOCK,
    // An inline block is placed inline (ie. on the same line as adjacent content), but it behaves as a block.
    GUI_STYLE_DISPLAY_INLINE_BLOCK,
    // display: none means that the element is not displayed at all (so you won't see it in the example either).
    GUI_STYLE_DISPLAY_NONE,
} gui_style_display_t;

// https://quirksmode.org/css/css2/position.html
typedef enum {
    // The element is positioned according to the Normal Flow of the document. The top, right, bottom, left, and z-index properties have no effect. This is the default value.
    GUI_STYLE_POSITION_STATIC,
    // The element is positioned according to the normal flow of the document, and then offset relative to itself based on the values of top, right, bottom, and left. The offset does not affect the position of any other elements; thus, the space given for the element in the page layout is the same as if position were static.
    GUI_STYLE_POSITION_RELATIVE,
    // The element is removed from the normal document flow, and no space is created for the element in the page layout. The element is positioned relative to its closest positioned ancestor (if any) or to the initial containing block. Its final position is determined by the values of top, right, bottom, and left.
    GUI_STYLE_POSITION_ABSOLUTE,
    // The element is removed from the normal document flow, and no space is created for the element in the page layout. The element is positioned relative to its initial containing block, which is the viewport in the case of visual media. Its final position is determined by the values of top, right, bottom, and left.
    GUI_STYLE_POSITION_FIXED,
} gui_style_position_t;

typedef struct {
    spacing_t size;
    color_t color;
    border_placement_t placement;
    line_style_t style;
} gui_border_t;

typedef struct {
    gui_style_display_t display;
    gui_style_position_t position;
    nullable_pt1_t left;
    nullable_pt1_t top;
    nullable_dim_t width;
    nullable_dim_t height;
    spacing_t padding;
    spacing_t margin;
    nullable_color_t bg_color;
    gui_border_t border;
} gui_style_t;


typedef struct {
    // the content bounds of the element, absolute or relative to its parent/siblings and without padding/border/margin/etc. added to it .
    bounds2_t content;
    // the inner bounds of the element where child content would start. includes padding but not border or margin.
    bounds2_t inner;
    // the outer bounds of the element with margin/border included where other layout elements will intersect.
    bounds2_t outer;
} gui_bounds_t;

typedef struct {
    // the content bounds of the element, absolute or relative to its parent/siblings and without padding/border/margin/etc. added to it .
    size2_t content;
    // the inner bounds of the element where child content would start. includes padding but not border or margin.
    size2_t inner;
    // the outer bounds of the element with margin/border included where other layout elements will intersect.
    size2_t outer;
} gui_size_t;

typedef struct {
    spacing_t inner;
    spacing_t outer;
} gui_spacing_t;

typedef enum {
    GUI_BOUNDS_CONTENT,
    GUI_BOUNDS_INNER,
    GUI_BOUNDS_OUTER,
} gui_bounds_types_t;



//======== GUI_ELEMENT ========//
typedef struct __gui_element {
    debug_name()
    id32_t id;
    gui_element_type_t element_type;
    gui_bounds_t bounds;
    gui_size_t size;
    gui_spacing_t spacing;
    // bounds2_t bounds_rel;
    // bounds2_t bounds_abs;
    gui_style_t style;
    bool is_visible;
    bool is_valid;
    gui_scene_elements_t *scene;
    struct __gui_element *parent;
    impl_t impl;
    void (*update)(struct __gui_element *self);
    void (*draw)(struct __gui_element *self);
    size2_t (*measure_content)(struct __gui_element *self);
    void (*calc_dimensions)(struct __gui_element *self);
    void (*calc_layout_size)(struct __gui_element *self, struct __gui_element *prev_sibling, struct __gui_element *next_sibling);
    void (*calc_layout_pos)(struct __gui_element *self, struct __gui_element *prev_sibling, struct __gui_element *next_sibling);
    void (*on_scene_changed)(struct __gui_element *self, gui_scene_elements_t *scene);
    void (*apply_theme)(struct __gui_element *self, gui_theme_t *theme);
    void (*dispose)(struct __gui_element *self);
} gui_element_t;

typedef struct {
    char *name;
    gui_element_type_t element_type;
    gui_style_t style;
    // color_t *bg_color;
    bool is_visible;
    // gui_border_t *border;
    gui_element_t *parent;
    gui_scene_elements_t *scene;
    void *impl;
    void (*draw)(struct __gui_element *self);
    void (*update)(struct __gui_element *self);
    size2_t (*measure_content)(struct __gui_element *self);
    void (*calc_dimensions)(struct __gui_element *self);
    void (*calc_layout_size)(struct __gui_element *self, struct __gui_element *prev_sibling, struct __gui_element *next_sibling);
    void (*calc_layout_pos)(struct __gui_element *self, struct __gui_element *prev_sibling, struct __gui_element *next_sibling);
    void (*on_scene_changed)(struct __gui_element *self, gui_scene_elements_t *scene);
    void (*apply_theme)(struct __gui_element *self, gui_theme_t *theme);
    void (*dispose)(struct __gui_element *self);
} gui_params_t;

#define GUI_PARAMS_DEFAULT \
    .element_type = ELEMENT_TYPE_BASE, \
    .name = NULL, \
    .parent = NULL, \
    .scene = NULL, \
    .draw = NULL, \
    .update = NULL, \
    .on_scene_changed = NULL, \
    .dispose = NULL, \
    .is_visible = true, \
    .style = { \
        .bg_color = NULL, \
        .display = GUI_STYLE_DISPLAY_INITIAL, \
        .position = GUI_STYLE_POSITION_STATIC, \
        .left = 0, \
        .top = 0, \
        .width = 0, \
        .height = 0, \
        .border = { \
            .style = LINE_STYLE_NONE, \
            .size = {0}, \
            .placement = BORDER_PLACEMENT_CENTER, \
            .color = COLOR_TRANSPARENT, \
        }, \
    }
#define GUI_PARAMS(...) CONFIG(gui_params_t, GUI_PARAMS_DEFAULT OPT_VARGS(__VA_ARGS__))





//======== GUI_CONTAINER ========//
typedef struct {
    gui_element_t *elem;
    gui_element_t base;
    gui_element_t **children;
    len_t child_count;
    rect2_t child_bounds;
    impl_t impl;
} gui_container_t;

typedef struct {
    gui_params_t base;
    impl_t impl;
} container_params_t;

#define CONTAINER_PARAMS_DEFAULT \
    .base = GUI_PARAMS(), \
    .impl = NULL
#define CONTAINER_PARAMS(...) CONFIG(container_params_t, CONTAINER_PARAMS_DEFAULT OPT_VARGS(__VA_ARGS__))
    




//======== GUI_SHAPE ========//
typedef enum {
    // when shape has child elements it will scale the shape to the calculated container bounds. 
    // when shape has no children it will scale the container bounds to the shape bounds.
    GUI_SHAPE_SCALE_AUTO,
    GUI_SHAPE_SCALE_ELEMENT,
    GUI_SHAPE_SCALE_SHAPE
} gui_shape_scaling_t;
typedef struct {
    gui_element_t *elem;
    gui_container_t base;
    shape_t shape;
    bounds2_t shape_get_bounds;
    gui_shape_scaling_t scaling_mode;
} gui_shape_t;

typedef struct {
    container_params_t base;
    gui_shape_scaling_t scaling_mode;
    shape_t shape;
} shape_params_t;

#define SHAPE_PARAMS_DEFAULT \
    .base = CONTAINER_PARAMS(), \
    .scaling_mode = GUI_SHAPE_SCALE_AUTO, \
    .shape = { \
        .type = SHAPE_RECT, \
        .precision = SHAPE_PRECISION_INT16, \
        .data = NULL \
    }
#define SHAPE_PARAMS(...) CONFIG(shape_params_t, SHAPE_PARAMS_DEFAULT OPT_VARGS(__VA_ARGS__))




//======== GUI_LABEL ========//
typedef struct {
    gui_element_t *elem;
    gui_element_t base;
    // const char *text;
    // TODO: should labels each have their own text buffer?
    // if they trust whatever text they are given, it could be 
    // a shared buffer and change by the time it is rendered or measured, etc.
    // the safest thing would be to copy it into a local buffer...
    char text_buf[GUI_LABEL_TEXT_MAX];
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

#define LABEL_PARAMS_DEFAULT \
    .base = GUI_PARAMS(), \
    .text = NULL, \
    .text_prop = NULL, \
    .font = NULL, \
    .font_size = 1, \
    .text_color = COLOR_WHITE, \
    .text_wrap = TEXT_WRAP_NONE
#define LABEL_PARAMS(...) CONFIG(label_params_t, LABEL_PARAMS_DEFAULT OPT_VARGS(__VA_ARGS__))





//======== GUI_SLIDER ========//

// typedef struct {
//     gui_element_t *elem;
//     gui_element_t base;
//     // gui_container_t base;
//     // gui_shape_t knob;
//     // gui_shape_t track;
//     // gui_shape_t fill;
//     gui_label_t label;
//     slider_color_theme_t *theme;
//     float value;
//     prop_t *value_prop;
//     vector2_t range;
//     vector2_t step;
//     bool is_vertical;
//     bool is_inverted;
//     char *label_text;
//     range_format_style_t value_format;
// } gui_slider_t;

// typedef struct {
//     gui_params_t base;
//     // shape_params_t knob;
//     // shape_params_t track;
//     // shape_params_t fill;
//     label_params_t label;
//     slider_color_theme_t *theme;
//     float value;
//     prop_t *value_prop;
//     vector2_t range;
//     vector2_t step;
//     bool is_vertical;
//     bool is_inverted;
//     char *label_text;
//     range_format_style_t value_format;
// } slider_params_t;

// #define SLIDER_PARAMS_DEFAULT \
//     .base = GUI_PARAMS(), \
//     .theme = NULL, \
//     .label = LABEL_PARAMS(), \
//     .theme = NULL, \
//     .value = 0, \
//     .value_prop = NULL, \
//     .range = { 0, 1 }, \
//     .step = { 0.01, 0.01 }, \
//     .is_vertical = false, \
//     .label_text = NULL, \
//     .value_format = RANGE_FORMAT_DECIMAL
// #define SLIDER_PARAMS(...) CONFIG(slider_params_t, SLIDER_PARAMS_DEFAULT OPT_VARGS(__VA_ARGS__))





//======== GUI_ROOT ========//
typedef struct {
    gui_element_t *elem;
    gui_container_t base;
} gui_root_t;


typedef struct {
    gui_interface_retained_t base;
    impl_t impl;
} gui_interface_elements_t;

//======== GUI_SCENE ========//
typedef struct __gui_scene_elements {
    gui_scene_retained_t base;
    gui_root_t root;
    gui_element_t *active_element;
    impl_t impl;
} gui_scene_elements_t;


// code_t gui_scene_retained_init(gui_scene_elements_t *self, gui_interface_retained_t *iface, 
//     char *name, gui_theme_t *theme, gui_scene_handler_t on_scene_enter,
//     gui_scene_handler_t on_scene_exit, gui_scene_handler_t on_scene_update, gui_scene_handler_t on_scene_draw,
//     gui_scene_handler_t on_scene_dispose);


extern gui_interface_elements_t gui_interface_elements_inst;

__decl_initializer__(gui_elements);


void gui_element_init(gui_element_t *self, gui_params_t *params);

void gui_label_init(gui_label_t *self, label_params_t *params);
code_t gui_label_set_text(gui_label_t *self, const char *text);

void gui_shape_init(gui_shape_t *self, shape_params_t *params);

void gui_container_init(gui_container_t *self, container_params_t *params);
void gui_container_add_child(gui_container_t *self, gui_element_t *child);

// code_t gui_slider_init(gui_slider_t *slider, slider_params_t *config);

code_t gui_scene_elements_init(gui_scene_elements_t *self, char *name, gui_theme_t *theme);
void gui_scene_add_element(gui_scene_elements_t *self, gui_element_t *elem);
// void gui_scene_update(gui_scene_t *self);
// void gui_scene_draw(gui_scene_t *self);

code_t gui_interface_elements_init(gui_interface_elements_t *self);

gui_border_t gui_border_uniform(dim_t size, color_t color, border_placement_t placement, line_style_t style);

#endif
#endif
