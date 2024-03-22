#pragma once

#include "t3/core.h"
#include "t3/math.h"
#include "t3/io.h"
#include <stdarg.h>


#define decl_bound_func(rt, st) \
struct __##st##_ctrl; \
typedef struct { \
    rt (*invoke)(struct __##st##_ctrl *sender); \
    struct __##st##_ctrl *owner; \
} bound_func_##st##_t; \
float invoke_ctrl_##st(bound_func_##st##_t *bfunc); // { return bfunc->invoke(bfunc->owner); }

#define bound_func(st, name) \
bound_func_##st##_t name

#define ctrl(ctrl, func_name) \
bound_func_##ctrl##_t *func_name##_ctrl

decl_bound_func(bool, sw2)
decl_bound_func(float, pot)


typedef float(*pot_ctrl_map_f)();
typedef bool(*sw2_ctrl_map_f)();
typedef int8_t(*sw3_ctrl_map_f)();
typedef int8_t(*rot_ctrl_map_f)();


typedef struct __pot_ctrl {
    input_adc_t *input;
    vector2_t range;
    algf_t *alg;
    bound_func(pot, get_value);
} pot_ctrl_t;

typedef struct __sw2_ctrl {
    input_pin_t *input;
    bound_func(sw2, get_value);
} sw2_ctrl_t;


pot_ctrl_t *pot_init(pot_ctrl_t *self, input_adc_t *input, float min, float max, algf_t *alg);
float pot_get_value(pot_ctrl_t *self);

sw2_ctrl_t *sw2_init(sw2_ctrl_t *self, input_pin_t *input);
bool sw2_get_value(sw2_ctrl_t *self);