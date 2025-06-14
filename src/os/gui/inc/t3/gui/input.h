#pragma once

#include "t3/io/controls.h"
#include "t3/math2d.h"
#include "t3/containers/stack.h"



#if OS_CAPS(GUI_INPUT)

typedef struct __gui_input gui_input_t;
typedef struct __gui_input_pointer gui_input_pointer_t;
typedef struct __gui_input_button gui_input_button_t;
typedef struct __gui_input_scroller gui_input_scroller_t;
typedef struct __gui_input_mgr gui_input_mgr_t;
typedef struct __gui_input_handler gui_input_handler_t;

// TODO: should there be a polling variation of these inputs? right now they depend on events
typedef enum {
    GUI_INPUT_TYPE_NONE,
    GUI_INPUT_TYPE_BUTTON = 1,
    GUI_INPUT_TYPE_SCROLLER = 2,
    GUI_INPUT_TYPE_POINTER = 4,
    GUI_INPUT_TYPE_CUSTOM = 8,
} gui_input_type_t;

typedef enum {
    GUI_INPUT_EVENT_NONE = 0,
    GUI_INPUT_EVENT_PRESS = 1,
    GUI_INPUT_EVENT_RELEASE = 2,
    GUI_INPUT_EVENT_CLICK = 4,
    GUI_INPUT_EVENT_MOVE = 8,
    GUI_INPUT_EVENT_VERTICAL_SCROLL = 16,
    GUI_INPUT_EVENT_HORIZONTAL_SCROLL = 32,
    GUI_INPUT_EVENT_HOVER = 64,
    GUI_INPUT_EVENT_DRAG = 128,
    GUI_INPUT_EVENT_DROP = 256,
    GUI_INPUT_EVENT_CUSTOM = 512,
} gui_input_event_t;

typedef struct __gui_input {
    gui_input_type_t input_type;
    gui_input_event_t events;
    impl_t impl;
    code_t (*impl_update)(gui_input_t *self, queue_t *event_queue);
    event_t on_input_event;
    uint32_t flags;
    uint32_t tag;
    bool is_enabled;
    bool is_active;
} gui_input_t;

typedef struct {
    gui_input_t *input;
    gui_input_type_t input_type;
    gui_input_event_t event_type;
    impl_t impl;
    size_t impl_size;
} gui_input_event_args_t;

typedef struct {
    gui_input_type_t input_type;
    gui_input_event_t events;
    impl_t impl;
    uint32_t flags;
    bool is_enabled;
    code_t (*impl_update)(gui_input_t *self, queue_t *event_queue);
} gui_input_config_t;

#define GUI_INPUT_CONFIG_DEFAULT \
    .input_type = GUI_INPUT_TYPE_NONE, \
    .events = GUI_INPUT_EVENT_NONE, \
    .impl = NULL, \
    .flags = 0, \
    .impl_update = NULL, \
    .is_enabled = true
#define GUI_INPUT_CONFIG(...) CONFIG(gui_input_config_t, GUI_INPUT_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))




typedef struct __gui_input_button {
    gui_input_t base;
    // args=gui_input_button_event_args_t
    event_t on_press;
    // args=gui_input_button_event_args_t
    event_t on_release;
    // args=gui_input_button_event_args_t
    event_t on_click;
    ticks_t click_timing_threshold;
} gui_input_button_t;

typedef struct {
    gui_input_event_args_t base;
    gui_input_button_t *btn;
    ptr_t src;
    gui_input_event_t event;
    ticks_t last_change;
} gui_input_button_event_args_t;

typedef struct {
    gui_input_config_t base;
    event_handler_t on_press_handler;
    event_handler_t on_release_handler;
    ticks_t click_timing_threshold;
#if OS_CAPS(IO_GPIO)
    io_pin_t *input;
#endif
#if OS_CAPS(IO_CONTROLS)
    btn_ctrl_t *btn;
#endif
} gui_input_button_config_t;

#if OS_CAPS(IO_GPIO)
#define __GUI_INPUT_BUTTON_GPIO_CONFIG_DEFAULT .input = NULL
#else
#define __GUI_INPUT_BUTTON_GPIO_CONFIG_DEFAULT 
#endif

#if OS_CAPS(IO_CONTROLS)
#define __GUI_INPUT_BUTTON_CTRL_CONFIG_DEFAULT .btn = NULL
#else
#define __GUI_INPUT_BUTTON_CTRL_CONFIG_DEFAULT 
#endif

#define GUI_INPUT_BUTTON_CONFIG_DEFAULT \
    .base = GUI_INPUT_CONFIG(), \
    .click_timing_threshold = to_ticks(100, TIME_PREC_MS), \
    .on_press_handler = NULL, \
    .on_release_handler = NULL, \
    __GUI_INPUT_BUTTON_GPIO_CONFIG_DEFAULT, \
    __GUI_INPUT_BUTTON_CTRL_CONFIG_DEFAULT
#define GUI_INPUT_BUTTON_CONFIG(...) CONFIG(gui_input_button_config_t, GUI_INPUT_BUTTON_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))




typedef enum {
    GUI_INPUT_SCROLL_NONE = 0,
    GUI_INPUT_SCROLL_UP = 1,
    GUI_INPUT_SCROLL_DOWN = 2,
    GUI_INPUT_SCROLL_LEFT = 4,
    GUI_INPUT_SCROLL_RIGHT = 8,
} gui_input_scroll_direction_t;

typedef struct __gui_input_scroller {
    gui_input_t base;
    gui_input_scroll_direction_t directions;
    // args=gui_input_scroll_event_args_t
    event_t on_scroll;
} gui_input_scroller_t;

typedef struct {
    gui_input_event_args_t base;
    gui_input_scroller_t *scroller;
    ptr_t src;
    gui_input_scroll_direction_t direction;
    pt2_t delta;
} gui_input_scroll_event_args_t;

typedef struct {
    gui_input_config_t base;
    event_handler_t on_scroll_handler;
#if OS_CAPS(IO_CONTROLS)
    rot_ctrl_t *rot_vertical;
    rot_ctrl_t *rot_horizontal;
    btn_ctrl_t *btn_up;
    btn_ctrl_t *btn_down;
    btn_ctrl_t *btn_left;
    btn_ctrl_t *btn_right;
#endif
#if OS_CAPS(IO_GPIO)
    io_pin_t *input_up;
    io_pin_t *input_down;
    io_pin_t *input_left;
    io_pin_t *input_right;
#endif
} gui_input_scroller_config_t;

#if OS_CAPS(IO_CONTROLS)
#define __GUI_INPUT_SCROLLER_CTRL_CONFIG_DEFAULT \
    .rot_vertical = NULL, \
    .rot_horizontal = NULL, \
    .btn_up = NULL, \
    .btn_down = NULL, \
    .btn_left = NULL, \
    .btn_right = NULL
#else
#define __GUI_INPUT_SCROLLER_CTRL_CONFIG_DEFAULT
#endif

#if OS_CAPS(IO_GPIO)
#define __GUI_INPUT_SCROLLER_GPIO_CONFIG_DEFAULT \
    .input_up = NULL, \
    .input_down = NULL, \
    .input_left = NULL, \
    .input_right = NULL
#else
#define __GUI_INPUT_SCROLLER_GPIO_CONFIG_DEFAULT
#endif

#define GUI_INPUT_SCROLLER_CONFIG_DEFAULT \
    .base = GUI_INPUT_CONFIG(), \
    .on_scroll_handler = NULL, \
    __GUI_INPUT_SCROLLER_CTRL_CONFIG_DEFAULT, \
    __GUI_INPUT_SCROLLER_GPIO_CONFIG_DEFAULT
#define GUI_INPUT_SCROLLER_CONFIG(...) CONFIG(gui_input_scroller_config_t, GUI_INPUT_SCROLLER_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))



typedef struct {
    gui_input_event_args_t base;
    gui_input_pointer_t *pointer;
    pt2_t pos;
    pt2_t delta;
} gui_input_pointer_event_args_t;

typedef struct __gui_input_pointer {
    gui_input_t base;
    gui_input_scroller_t *scroll;
    gui_input_button_t *buttons;
    slen_t button_count;
    event_t on_move;
} gui_input_pointer_t;


typedef enum {
    // the input event was not handled by the input handler
    GUI_INPUT_HANDLER_RESULT_UNHANDLED,
    // the input event was handled by the input handler but not consumed so it may bubble up to other handlers
    GUI_INPUT_HANDLER_RESULT_HANDLED,
    // the input event was handled by the input handler and consumed, it will not bubble up to other handlers
    GUI_INPUT_HANDLER_RESULT_CONSUMED,
    // the input handler wants to invalidate the event queue, e.g. to prevent further processing of events
    // this is useful when the input handler makes a change that renders any further input events irrelevant
    // such as a scene change or a state change that affects the input handling logic
    GUI_INPUT_HANDLER_RESULT_INVALIDATE_QUEUE, 
    // the input handler encountered an error while processing the input event
    GUI_INPUT_HANDLER_RESULT_ERROR,
} gui_input_handler_result_t;

typedef gui_input_handler_result_t (*gui_input_handler_fn)(gui_input_handler_t *handler, gui_input_event_args_t *eargs);

typedef struct __gui_input_handler {
    gui_input_handler_fn handler;
    impl_t impl;
    void *user_data;
} gui_input_handler_t;

typedef struct __gui_input_mgr {
    gui_input_t **inputs;
    slen_t input_count;
    queue_t event_queue;
    stack_t handler_stack;
} gui_input_mgr_t;


code_t gui_input_mgr_init(gui_input_mgr_t *self, gui_input_t **inputs, slen_t input_count);
code_t gui_input_mgr_update(gui_input_mgr_t *self);
code_t gui_input_mgr_add(gui_input_mgr_t *self, gui_input_t *input);
code_t gui_input_mgr_remove(gui_input_mgr_t *self, gui_input_t *input);
code_t gui_input_mgr_add_handler(gui_input_mgr_t *self, gui_input_handler_t *handler);
code_t gui_input_mgr_remove_handler(gui_input_mgr_t *self, gui_input_handler_t *handler);
code_t gui_input_mgr_handle_input(gui_input_mgr_t *self);
void gui_input_mgr_clear_events(gui_input_mgr_t *self);
void gui_input_mgr_dispose(gui_input_mgr_t *self);

code_t gui_input_update(gui_input_t *self, queue_t *event_queue);

code_t gui_input_button_init(gui_input_button_t *self, gui_input_button_config_t *config);
#if OS_CAPS(IO_CONTROLS)
code_t gui_input_button_init_from_btn(gui_input_button_t *self, btn_ctrl_t *btn, 
    gui_input_button_config_t *config);
#endif

code_t gui_input_scroller_init(gui_input_scroller_t *self, gui_input_scroll_direction_t directions,
    gui_input_scroller_config_t *config);
#if OS_CAPS(IO_CONTROLS)
code_t gui_input_scroller_init_from_rot(gui_input_scroller_t *self, rot_ctrl_t *rot_vertical, 
    rot_ctrl_t *rot_horizontal, gui_input_scroller_config_t *config);
#endif

#endif