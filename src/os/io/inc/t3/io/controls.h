#pragma once


#include "t3/core.h"
#include "t3/core/time.h"
#include "t3/component.h"
#include "t3/core/events.h"
#include "t3/nullable.h"
#include "t3/props.h"
#include "t3/math.h"
#include "t3/math2df.h"
#include "t3/io/pins.h"
#include "t3/io/adc.h"
#include "t3/io/board.h"
#include <stdarg.h>



#if OS_CAPS(IO_CONTROLS)


#define CONTROLS_USE_IRQ_DEFAULT false
#define POT_CTRL_SNAP_RANGE_DEFAULT 0.01f
#define CTRL_NAME_MAX_LEN 16

#ifndef CTRL_LOG
#if OS_CAPS(CORE_LOG)
#define CTRL_LOG self->base.log
#else
#define CTRL_LOG NULL
#endif
#endif

#if OS_CAPS(CORE_LOG)
#define CTRL_LOG_CONFIG_DEFAULT , .log_config = NULL, .log = NULL
#define ctrl_debug(_msg, ...) CTRL_LOG != NULL ? component_debug(CTRL_LOG, _msg OPT_VARGS(__VA_ARGS__)) : debug(_msg OPT_VARGS(__VA_ARGS__));
#define ctrl_verbose(_msg, ...) CTRL_LOG != NULL ? component_verbose(CTRL_LOG, _msg OPT_VARGS(__VA_ARGS__)) : verbose(_msg OPT_VARGS(__VA_ARGS__));
#define ctrl_info(_msg, ...) CTRL_LOG != NULL ? component_info(CTRL_LOG, _msg OPT_VARGS(__VA_ARGS__)) : info(_msg OPT_VARGS(__VA_ARGS__));
#define ctrl_warn(_msg, ...) CTRL_LOG != NULL ? component_warn(CTRL_LOG, _msg OPT_VARGS(__VA_ARGS__)) : warn(_msg OPT_VARGS(__VA_ARGS__));
#define ctrl_error(_code, _msg, ...) CTRL_LOG != NULL ? component_error(CTRL_LOG, _code, _msg OPT_VARGS(__VA_ARGS__)) : error(_code, _msg OPT_VARGS(__VA_ARGS__));
#define ctrl_fatal(_code, _msg, ...) CTRL_LOG != NULL ? component_fatal(CTRL_LOG, _code, _msg OPT_VARGS(__VA_ARGS__)) : fatal(_code, _msg OPT_VARGS(__VA_ARGS__));
#else
#define CTRL_LOG_CONFIG_DEFAULT
#define ctrl_debug(_msg, ...)
#define ctrl_verbose(_msg, ...)
#define ctrl_info(_msg, ...)
#define ctrl_warn(_msg, ...)
#define ctrl_error(_code, _msg, ...)
#define ctrl_fatal(_code, _msg, ...)
#endif

typedef enum {
    CTRL_TYPE_BTN,
    CTRL_TYPE_POT,
    CTRL_TYPE_POT2,
    CTRL_TYPE_ROT,
    CTRL_TYPE_SW2,
    CTRL_TYPE_SW3,
    CTRL_TYPE_JOY2,
    CTRL_TYPE_CUSTOM,
} ctrl_type_t;

typedef enum {
    CTRL_UPDATE_MODE_NONE = 0,
    // update via the ctrl_mgr update handler
    CTRL_UPDATE_MODE_MGR,
    CTRL_UPDATE_MODE_IRQ,
    CTRL_UPDATE_MODE_EVENT,
} ctrl_update_mode_t;

typedef enum {
    DUAL_GANG_FORWARD_REVERSE,
    DUAL_GANG_REVERSE_FORWARD,
} dual_gang_mode_t;

typedef unsigned short ctrl_id_t;

#define ROT_DIR_NONE 0
#define ROT_DIR_CW 1
#define ROT_DIR_CCW -1

#define decl_ctrl_func(rt, st) \
struct __##st##_ctrl; \
typedef struct { \
    rt (*invoke)(struct __##st##_ctrl *sender); \
    struct __##st##_ctrl *owner; \
} bound_func_##st##_t; \
float invoke_ctrl_##st(bound_func_##st##_t *bfunc); // { return bfunc->invoke(bfunc->owner); }

#define ctrl_func(st, name) \
bound_func_##st##_t name

// TODO: should the suffix be static _ctrl? or the type of the control? i.e. volume_ctrl vs. volume_pot
#define CTRL(_ctrl_type, _field_name) \
bound_func_##_ctrl_type##_t *_field_name##_ctrl

decl_ctrl_func(bool, sw2)
decl_ctrl_func(bool, btn)
decl_ctrl_func(float, pot)
decl_ctrl_func(vector2_t, pot2)
decl_ctrl_func(vector2_t, joy2)


typedef float(*pot_ctrl_map_f)();
typedef bool(*sw2_ctrl_map_f)();
typedef int8_t(*sw3_ctrl_map_f)();
typedef bool(*btn_ctrl_map_f)();
typedef int8_t(*rot_ctrl_map_f)();

#define make_ctrl_event(Tret, Tctrl, name) \
make_event(Tret, Tctrl##_##name, struct __##Tctrl##_##ctrl sender)

#define ctrl_event(Tctrl, name) \
    Tctrl##_##name##_e name

// make_ctrl_event(void, btn, pressed);

typedef struct __ctrl ctrl_t;
typedef struct __ctrl_impl ctrl_impl_t;
// TODO: can we remove clock from this handler? it's not used in all cases and 
// is available on ctrl_mgr
typedef void(*ctrl_update_handler_d)(ctrl_t *ctrl);


typedef struct __ctrl {
    ctrl_id_t id;
    ctrl_type_t ctrl_type;
    impl_t impl;
    ctrl_update_handler_d update;
#if OS_CAPS(CORE_PROPS)
    prop_t *prop;
#endif
    event_t *update_trigger;
    bool use_irq;
    bool use_value_cache;
    debug_name()
#if OS_CAPS(CORE_LOG)
    component_log_t *log;
#endif
} ctrl_t;

typedef struct __ctrl_impl {
    ctrl_t base;
} ctrl_impl_t;

typedef struct {
    debug_name()
#if OS_CAPS(CORE_PROPS)
    prop_t *prop;
#endif
    event_t *update_trigger;
    bool use_irq;
    bool use_value_cache;
#if OS_CAPS(CORE_LOG)
    component_log_t *log;
    log_config_t *log_config;
#endif
} ctrl_config_t;

#if OS_CAPS(CORE_PROPS)
#define CTRL_CONFIG_PROPS_DEFAULT \
    .prop = NULL,
#else
#define CTRL_CONFIG_PROPS_DEFAULT
#endif

#define CTRL_CONFIG_DEFAULT \
    debug_name_init_empty() \
    CTRL_CONFIG_PROPS_DEFAULT \
    .update_trigger = NULL, \
    .use_irq = CONTROLS_USE_IRQ_DEFAULT, \
    .use_value_cache = false \
    CTRL_LOG_CONFIG_DEFAULT
#define CTRL_CONFIG(...) CONFIG(ctrl_config_t, CTRL_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))






typedef struct __pot_ctrl {
    ctrl_t base;
    input_adc_t *input;
    vector2_t range;
    vector2_t snap_range;
    float change_threshold;
    algf_t *alg;
    ctrl_func(pot, get_value);
#if OS_CAPS(CORE_EVENTS)
    // args=float_changed_event_args_t
    event_t on_change;
#endif
} pot_ctrl_t;

typedef struct {
    ctrl_config_t base;
    vector2_t range;
    vector2_t snap_range;
    float change_threshold;
    algf_t *alg;
} pot_ctrl_config_t;

#define POT_CTRL_CONFIG_DEFAULT \
    .base = CTRL_CONFIG(.use_irq = false), \
    .range = { .x = 0.0f, .y = 1.0f }, \
    .snap_range = { POT_CTRL_SNAP_RANGE_DEFAULT, POT_CTRL_SNAP_RANGE_DEFAULT }, \
    .change_threshold = 0.02f, \
    .alg = NULL

#define POT_CTRL_CONFIG(...) CONFIG(pot_ctrl_config_t, POT_CTRL_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))



// dual-gang potentiometer
typedef struct __pot2_ctrl {
    ctrl_t base;
    pot_ctrl_t pot_f;
    pot_ctrl_t pot_r;
    dual_gang_mode_t mode;
    ctrl_func(pot2, get_value);
#if OS_CAPS(CORE_EVENTS)
    // args=vector2_changed_event_args_t
    event_t on_change;
#endif
} pot2_ctrl_t;

typedef struct {
    ctrl_config_t base;
    pot_ctrl_config_t pot_f;
    pot_ctrl_config_t pot_r;
    dual_gang_mode_t mode;
} pot2_ctrl_config_t;

#define POT2_CTRL_CONFIG_DEFAULT \
    .base = CTRL_CONFIG(.use_irq = false), \
    .pot_f = POT_CTRL_CONFIG(), \
    .pot_r = POT_CTRL_CONFIG(), \
    .mode = DUAL_GANG_FORWARD_REVERSE
#define POT2_CTRL_CONFIG(...) CONFIG(pot2_ctrl_config_t, POT2_CTRL_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))




// sw2_ctrl represents a 2-way switch type control, which has two states: active and inactive.
// the two states are arbitrary and can represent any states that the user wants.
// The switch is either active high or active low, depending on the configuration.
// The switch is a toggle, not a momentary press like a btn_ctrl.
typedef struct __sw2_ctrl {
    ctrl_t base;
    io_pin_t *input;
    // bool active_high;
    bool was_active;
    ticks_t last_change;
#if OS_CAPS(CORE_EVENTS)
    event_t on_activated;
    event_t on_deactivated;
    event_t on_change;
#endif
    ctrl_func(sw2, get_value);
} sw2_ctrl_t;

typedef struct {
    ctrl_config_t base;
    nullable_bool_t active_high;
    nullable_bool_t use_pull;
} sw2_ctrl_config_t;

#define SW2_CTRL_CONFIG_DEFAULT \
    .base = CTRL_CONFIG(), \
    .active_high = NULLABLE_EMPTY(bool), \
    .use_pull = false

#define SW2_CTRL_CONFIG(...) CONFIG(sw2_ctrl_config_t, SW2_CTRL_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))


// btn_ctrl represents a temporary push-button type control, which has a normal resting state,
// and a pressed state. The pressed state is active for a short time, and then returns to the
// normal state. The pressed state is not a toggle, but a momentary press.
typedef struct __btn_ctrl {
    ctrl_t base;
    io_pin_t *input;
    ticks_t debounce;
    // was the button active in the previous frame?
    bool was_held;
    // is the button currently active?
    bool is_held;
    // was the button pressed/activated in the current frame?
    bool was_pressed;
    // was the button released/deactivated in the current frame?
    bool was_released;
    ticks_t last_change;
    bound_func_b is_pressed;
#if OS_CAPS(CORE_EVENTS)
    event_t on_pressed;
    event_t on_released;
#endif
    // ctrl_func(btn, get_value);
} btn_ctrl_t;

typedef struct {
    ctrl_config_t base;
    nullable_bool_t active_high;
    ticks_t debounce;
} btn_ctrl_config_t;

#define BTN_CTRL_CONFIG_DEFAULT \
    .base = CTRL_CONFIG(), \
    .active_high = NULLABLE_EMPTY(bool), \
    .debounce = to_ticks(50, TIME_PREC_MS)

#define BTN_CTRL_CONFIG(...) CONFIG(btn_ctrl_config_t, BTN_CTRL_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))



typedef struct __rot_ctrl {
    ctrl_t base;
    io_pin_t *a;
    io_pin_t *b;
    btn_ctrl_t sw;
    int8_t dir;
    ticks_t debounce;
    ticks_t last_change;
#if OS_CAPS(CORE_EVENTS)
    event_t on_rotate;
#endif
} rot_ctrl_t;

typedef struct {
    ctrl_config_t base;
    btn_ctrl_config_t sw_config;
    ticks_t debounce;
} rot_ctrl_config_t;

#define ROT_CTRL_CONFIG_DEFAULT \
    .base = CTRL_CONFIG(), \
    .sw_config = BTN_CTRL_CONFIG(), \
    .debounce = to_ticks(150, TIME_PREC_MS)
#define ROT_CTRL_CONFIG(...) CONFIG(rot_ctrl_config_t, ROT_CTRL_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))





typedef enum {
    JOY2_AXIS_NORMAL,
    JOY2_AXIS_ROTATE_90,
    JOY2_AXIS_ROTATE_180,
    JOY2_AXIS_ROTATE_270,
    JOY2_AXIS_FLIP_X,
    JOY2_AXIS_FLIP_Y,
    JOY2_AXIS_FLIP_XY,
} joy2_axis_t;

typedef struct __joy2_ctrl {
    ctrl_t base;
    pot_ctrl_t x;
    pot_ctrl_t y;
    btn_ctrl_t *btn;
    joy2_axis_t axis;
    ctrl_func(joy2, get_value);
} joy2_ctrl_t;

typedef struct {
    ctrl_config_t base;
    pot_ctrl_config_t x;
    pot_ctrl_config_t y;
    btn_ctrl_config_t btn;
    io_pin_t *btn_pin;
    btn_ctrl_t *btn_inst;
    joy2_axis_t axis;
} joy2_config_t;

#define JOY2_CTRL_CONFIG_DEFAULT \
    .base = CTRL_CONFIG(), \
    .x = POT_CTRL_CONFIG(), \
    .y = POT_CTRL_CONFIG(), \
    .btn = BTN_CTRL_CONFIG(), \
    .btn_pin = NULL, \
    .btn_inst = NULL, \
    .axis = JOY2_AXIS_NORMAL
#define JOY2_CTRL_CONFIG(...) CONFIG(joy2_config_t, JOY2_CTRL_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))


#if OS_CAPS(IO_IRQ)
typedef code_t(*ctrl_irq_callbak_d)(ctrl_t *ctrl, uint32_t event_mask);

typedef struct {
    ctrl_t *ctrl;
    irq_t *irq;
    pin_number_t pin_num;
    ctrl_irq_callbak_d callback;
    uint32_t event_mask;
} ctrl_irq_reg_t;
#endif

typedef struct {
    // ctrl_t **ctrls;
    // uint8_t nctrls;
    arraylist_t ctrls;
#if OS_CAPS(IO_IRQ)
    bool irq_enabled;
    // ctrl_irq_reg_t *irq_reg;
    arraylist_t irq_reg_list;
    stopwatch_t *clock;
    // uint8_t nirq_reg;
    // minimum time between updates, 0 for no limit
    ticks_t update_interval;
#endif
} ctrl_mgr_t;

typedef struct {
    stopwatch_t *clock;
    len_t control_count_hint;
    bool enable_irq;
    pool_t *ctrl_logs;
    // minimum time between updates, 0 for no limit
    ticks_t update_interval;
} ctrl_mgr_config_t;

#define CTRL_MGR_CONFIG_DEFAULT \
    .clock = NULL, \
    .control_count_hint = 0, \
    .enable_irq = CONTROLS_USE_IRQ_DEFAULT, \
    .ctrl_logs = NULL, \
    .update_interval = 0
#define CTRL_MGR_CONFIG(...) CONFIG(ctrl_mgr_config_t, CTRL_MGR_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))

#if HAL_CAPS(GPIO)
//**** BUTTON ****//
code_t btn_init(btn_ctrl_t *self, io_pin_t *pin, btn_ctrl_config_t *config);
bool btn_get_value(btn_ctrl_t *self);
void btn_dispose(btn_ctrl_t *self);

//**** POTENTIOMETER ****//
code_t pot_init(pot_ctrl_t *self, input_adc_t *input, pot_ctrl_config_t *config);
float pot_get_value(pot_ctrl_t *self);

code_t pot2_init(pot2_ctrl_t *self, input_adc_t *input_f, input_adc_t *input_r, pot2_ctrl_config_t *config);
vector2_t pot2_get_value(pot2_ctrl_t *self);

//**** 2-WAY SWITCH ****//
code_t sw2_init(sw2_ctrl_t *self, io_pin_t *input, sw2_ctrl_config_t *config);
bool sw2_get_value(sw2_ctrl_t *self);

//**** ROTARY ENCODER ****//
code_t rot_init(rot_ctrl_t *self, io_pin_t *a, io_pin_t *b, io_pin_t *sw, rot_ctrl_config_t *config);
void rot_dispose(rot_ctrl_t *self);

//**** JOYSTICK 2-DIM ****//
code_t joy2_init(joy2_ctrl_t *self, input_adc_t *x, input_adc_t *y, joy2_config_t *config);
vector2_t joy2_get_value(joy2_ctrl_t *self);
void joy2_dispose(joy2_ctrl_t *self);

//**** CONTROL MANAGER ****//
code_t ctrl_mgr_init(board_t *board, ctrl_mgr_config_t *config);
code_t ctrl_mgr_update();

ctrl_update_mode_t ctrl_get_update_mode(ctrl_t *ctrl);

extern ctrl_mgr_t ctrl_mgr;

#endif

#endif