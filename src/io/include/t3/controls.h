#pragma once

#include "t3/core.h"
#include "t3/events.h"
#include "t3/math.h"
#include "t3/io.h"
#include <stdarg.h>

typedef struct {
    void *owner;
    float (*invoke)(void *owner);
} bound_func_f;

typedef struct {
    void *owner;
    int32_t (*invoke)(void *owner);
} bound_func_i;

typedef struct {
    void *owner;
    bool (*invoke)(void *owner);
} bound_func_b;

typedef struct {
    void *owner;
    void (*invoke)(void *owner);
} bound_func_v;

typedef struct {
    void *owner;
    void *(*invoke)(void *owner);
} bound_func_p;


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

make_ctrl_event(void, btn, pressed);

typedef struct __pot_ctrl {
    input_adc_t *input;
    vector2_t range;
    algf_t *alg;
    ctrl_func(pot, get_value);
} pot_ctrl_t;

typedef struct __sw2_ctrl {
    input_pin_t *input;
    ctrl_func(sw2, get_value);
} sw2_ctrl_t;

typedef struct __btn_ctrl {
    io_pin_t *input;
    bound_func_b is_pressed;
    ctrl_event(btn, pressed);
    ctrl_func(btn, get_value);
} btn_ctrl_t;


typedef struct __rot_ctrl {
    btn_ctrl_t *forward;
    btn_ctrl_t *backward;
    btn_ctrl_t *push;
} rot_ctrl_t;

pot_ctrl_t *pot_init(pot_ctrl_t *self, input_adc_t *input, float min, float max, algf_t *alg);
float pot_get_value(pot_ctrl_t *self);

sw2_ctrl_t *sw2_init(sw2_ctrl_t *self, input_pin_t *input);
bool sw2_get_value(sw2_ctrl_t *self);