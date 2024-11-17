#pragma once


#include "t3/core.h"
#include "t3/core/time.h"
#include "t3/core/events.h"
#include "t3/math.h"
#include "t3/io/pins.h"
#include "t3/io/adc.h"
#include "t3/io/board.h"
#include <stdarg.h>

#if OS_CAPS(IO_CONTROLS)

typedef enum {
    CTRL_TYPE_BTN = 0,
    CTRL_TYPE_POT = 1,
    CTRL_TYPE_ROT = 2,
    CTRL_TYPE_SW2 = 3,
    CTRL_TYPE_SW3 = 4
} ctrl_type_t;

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

#define ctrl(ctrl, func_name) \
bound_func_##ctrl##_t *func_name##_ctrl

decl_ctrl_func(bool, sw2)
decl_ctrl_func(bool, btn)
decl_ctrl_func(float, pot)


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

struct __ctrl;
typedef void(*ctrl_update_handler_d)(struct __ctrl *ctrl, stopwatch_t *clock);

typedef struct __ctrl {
    ctrl_id_t id;
    ctrl_type_t type;
    void *impl;
    ctrl_update_handler_d update;
} ctrl_t;

typedef struct __pot_ctrl {
    ctrl_t base;
    input_adc_t *input;
    vector2_t range;
    algf_t *alg;
    ctrl_func(pot, get_value);
} pot_ctrl_t;

typedef struct __sw2_ctrl {
    ctrl_t base;
    io_pin_t *input;
    ctrl_func(sw2, get_value);
} sw2_ctrl_t;

typedef struct __btn_ctrl {
    ctrl_t base;
    io_pin_t *input;
    bool was_held;
    bool is_held;
    ticks_t last_change;
    bound_func_b is_pressed;
    event_t on_pressed;
    event_t on_released;
    // ctrl_func(btn, get_value);
} btn_ctrl_t;

typedef struct __rot_ctrl {
    ctrl_t base;
    io_pin_t *a;
    io_pin_t *b;
    btn_ctrl_t sw;
    int8_t dir;
    ticks_t last_change;
    event_t on_rotate;
} rot_ctrl_t;

typedef code_t(*ctrl_irq_callbak_d)(ctrl_t *ctrl, uint32_t event_mask);

typedef struct {
    ctrl_t *ctrl;
    ctrl_irq_callbak_d callback;
    uint32_t event_mask;
} ctrl_irq_reg_t;

typedef struct {
    ctrl_t **ctrls;
    uint8_t nctrls;
    bool irq_enabled;
    ctrl_irq_reg_t *irq_reg;
    uint8_t nirq_reg;
} ctrl_mgr_t;

#if HAL_CAPS(GPIO)
//**** BUTTON ****//
btn_ctrl_t *btn_init(btn_ctrl_t *self, io_pin_t *pin, bool active_high, bool use_irq);
void btn_dispose(btn_ctrl_t *self);

//**** POTENTIOMETER ****//
pot_ctrl_t *pot_init(pot_ctrl_t *self, input_adc_t *input, float min, float max, algf_t *alg);
float pot_get_value(pot_ctrl_t *self);

//**** 2-WAY SWITCH ****//
sw2_ctrl_t *sw2_init(sw2_ctrl_t *self, io_pin_t *input);
bool sw2_get_value(sw2_ctrl_t *self);

//**** ROTARY ENCODER ****//
rot_ctrl_t *rot_init(rot_ctrl_t *self, io_pin_t *a, io_pin_t *b, io_pin_t *sw, bool use_irq);
void rot_dispose(rot_ctrl_t *self);

//**** CONTROL MANAGER ****//
void ctrl_mgr_init(board_t *board, bool enable_irq);
void ctrl_mgr_update(stopwatch_t *clock);

extern ctrl_mgr_t ctrl_mgr;

#endif

#endif